/*
 * Adapter between the Android 8.1 radio service (rild + libril, HIDL) and the stock KitKat
 * MediaTek vendor RIL (mtk-ril.so).
 *
 * rild loads this library as its vendor RIL. It loads mtk-ril.so and takes the place of the
 * stock librilmtk.so for it:
 *  - every request runs on the "proxy" thread of the AT channel it belongs to, because
 *    mtk-ril.so finds its channel from the calling thread or from the request token;
 *  - requests, responses and events that MediaTek changed are converted to the AOSP form;
 *  - requests that the stock RIL does not know are answered here.
 */
#define LOG_TAG "RILSHIM"

#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include <atomic>
#include <deque>
#include <string>
#include <vector>

#include <cutils/properties.h>
#include <log/log_radio.h>
#define RIL_SHLIB  // RIL_Env and the prototype of RIL_Init
#include <telephony/ril.h>

#define VENDOR_RIL "/system/lib/mtk-ril.so"

namespace {

enum { PROXY_COUNT = 12 };
enum { PROXY_URC_REPLY = 2 };

// MediaTek requests and events
enum {
    MTK_REQUEST_DUAL_SIM_MODE_SWITCH = 2012,
    MTK_REQUEST_SET_GPRS_CONNECT_TYPE = 2016,
    MTK_REQUEST_SET_GPRS_TRANSFER_TYPE = 2017,
    MTK_REQUEST_SET_CALL_INDICATION = 2036,

    MTK_UNSOL_FIRST = 3000,
    MTK_UNSOL_CALL_PROGRESS_INFO = 3004,
    MTK_UNSOL_SIM_INSERTED_STATUS = 3007,
    MTK_UNSOL_INCOMING_CALL_INDICATION = 3014,
    MTK_UNSOL_SIM_MISSING = 3015,
    MTK_UNSOL_PS_NETWORK_STATE_CHANGED = 3022,
    MTK_UNSOL_SIM_PLUG_OUT = 3027,
    MTK_UNSOL_SIM_PLUG_IN = 3028,
};

// The callbacks that mtk-ril.so expects from its librilmtk.so
struct MtkEnv {
    void (*onRequestComplete)(RIL_Token, RIL_Errno, void*, size_t);
    void (*onUnsolicitedResponse)(int, const void*, size_t, int);
    void (*requestTimedCallback)(RIL_TimedCallback, void*, const struct timeval*);
    void (*requestProxyTimedCallback)(RIL_TimedCallback, void*, const struct timeval*, int);
    int (*queryMyChannelId)(RIL_Token);
    int (*queryMyProxyIdByThread)();
};

// Request data that stays valid until the proxy thread has used it
struct Args {
    std::vector<char> buf;
    std::vector<char*> strings;

    char* dup(const char* s) {
        if (s == nullptr) return nullptr;
        char* c = strdup(s);
        strings.push_back(c);
        return c;
    }
    ~Args() { for (char* s : strings) free(s); }
};

struct Request {
    RIL_Token token = nullptr;  // libril's token, null for requests made here
    int request = 0;            // as libril knows it
    int mtkRequest = 0;         // as mtk-ril.so knows it
    int proxy = 0;
    Args args;
    void* data = nullptr;
    size_t len = 0;
};

struct Work {
    Request* req;
    RIL_TimedCallback callback;
    void* param;
};

struct Proxy {
    pthread_t thread;
    pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
    std::deque<Work> queue;
};

const struct RIL_Env* sEnv;
const RIL_RadioFunctions* sMtk;
RIL_RadioFunctions sFuncs;
Proxy sProxies[PROXY_COUNT];

// AT channel of requests 1..111, from the command table of the stock librilmtk.so
const signed char kProxy[] = {
    -1, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 3, 0, 0, 0, 0, 0, 2, 2, 1,  // 0
    1, 1, 1, 3, 2, 3, 3, 4, 3, 2, 2, 3, 2, 3, 2, 3, 2, 2, 1, 1,   // 20
    2, 4, 3, 3, 2, 1, 1, 1, 1, 2, 2, 1, 0, 2, 2, 2, 4, 4, 3, 5,   // 40
    1, 1, 2, 3, 3, 1, 1, 3, 3, 3, 3, 3, 2, 3, 3, 2, 1, 1, 1, 1,   // 60
    1, 1, 2, 2, 2, 2, 2, 3, 3, 2, 3, 3, 3, 3, 3, 3, 3, 3, 1, 2,   // 80
    2, 2, 3, 3, 3, 3, 3, 2, 1, 2, 1, 4,                           // 100
};
static_assert(sizeof(kProxy) == 112, "one entry per request");

int currentProxy() {
    pthread_t self = pthread_self();
    for (int i = 0; i < PROXY_COUNT; i++)
        if (pthread_equal(sProxies[i].thread, self)) return i;
    return -1;
}

void enqueue(int proxy, const Work& work) {
    if (proxy < 0 || proxy >= PROXY_COUNT) {
        RLOGE("no proxy %d, using 0", proxy);
        proxy = 0;
    }
    Proxy& p = sProxies[proxy];
    pthread_mutex_lock(&p.lock);
    p.queue.push_back(work);
    pthread_cond_signal(&p.cond);
    pthread_mutex_unlock(&p.lock);
}

void* proxyLoop(void* arg) {
    Proxy& p = *static_cast<Proxy*>(arg);
    // The thread ids are written while the threads start: wait until all of them are known
    static pthread_mutex_t* const started = &sProxies[0].lock;
    pthread_mutex_lock(started);
    pthread_mutex_unlock(started);
    for (;;) {
        pthread_mutex_lock(&p.lock);
        while (p.queue.empty()) pthread_cond_wait(&p.cond, &p.lock);
        Work w = p.queue.front();
        p.queue.pop_front();
        pthread_mutex_unlock(&p.lock);
        if (w.req != nullptr) {
            // The request may be completed and freed before onRequest() returns, but the
            // vendor RIL can still be reading its data: keep that until it is back.
            Args args;
            std::swap(args, w.req->args);
            sMtk->onRequest(w.req->mtkRequest, w.req->data, w.req->len, w.req);
        } else {
            w.callback(w.param);
        }
    }
    return nullptr;
}

bool startProxies() {
    bool ok = true;
    pthread_mutex_lock(&sProxies[0].lock);
    for (Proxy& p : sProxies) {
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        int err = pthread_create(&p.thread, &attr, proxyLoop, &p);
        pthread_attr_destroy(&attr);
        if (err != 0) {
            RLOGE("cannot start a proxy thread: %s", strerror(err));
            ok = false;
            break;
        }
    }
    pthread_mutex_unlock(&sProxies[0].lock);
    return ok;
}

// ---- requests ----

void setBytes(Request* r, const void* data, size_t len) {
    if (data == nullptr || len == 0) return;
    const char* c = static_cast<const char*>(data);
    r->args.buf.assign(c, c + len);
    r->data = r->args.buf.data();
    r->len = len;
}

void setInts(Request* r, std::vector<int> v) { setBytes(r, v.data(), v.size() * sizeof(int)); }

void setString(Request* r, const void* data) {
    r->data = r->args.dup(static_cast<const char*>(data));
    r->len = sizeof(char*);
}

void setStrings(Request* r, const void* data, size_t len) {
    setBytes(r, data, len);
    char** s = static_cast<char**>(r->data);
    for (size_t i = 0; i < r->len / sizeof(char*); i++) s[i] = r->args.dup(s[i]);
}

void submit(Request* r) { enqueue(r->proxy, Work{r, nullptr, nullptr}); }

void sendLocal(int mtkRequest, int proxy, std::vector<int> ints) {
    Request* r = new Request;
    r->mtkRequest = mtkRequest;
    r->proxy = proxy;
    setInts(r, std::move(ints));
    submit(r);
}

// What Android asked for last. The stock RIL reports "SIM absent", which counts as on, also when
// the radio is off, so the state is kept here.
std::atomic<bool> sRadioOn(false);

void setRadioPower(Request* r, bool on) {
    // 3 = both SIM slots on, 0 = radio off with the modem running. The stock flight mode (-1)
    // shuts the modem down, and Android 8.1 switches the radio off once at every start.
    r->mtkRequest = MTK_REQUEST_DUAL_SIM_MODE_SWITCH;
    r->proxy = 3;
    setInts(r, {on ? 3 : 0});
    sRadioOn = on;
}

void onRequest(int request, void* data, size_t len, RIL_Token t) {
    if (request == RIL_REQUEST_ALLOW_DATA || request == RIL_REQUEST_SET_UICC_SUBSCRIPTION) {
        // One SIM: always allowed and always active
        sEnv->OnRequestComplete(t, RIL_E_SUCCESS, nullptr, 0);
        return;
    }
    bool known = request > 0 && request < (int) sizeof(kProxy);
    switch (request) {
        // No CDMA in this modem
        case RIL_REQUEST_CDMA_SET_SUBSCRIPTION_SOURCE:
        case RIL_REQUEST_CDMA_SET_ROAMING_PREFERENCE:
        case RIL_REQUEST_CDMA_QUERY_ROAMING_PREFERENCE:
        case RIL_REQUEST_CDMA_SET_PREFERRED_VOICE_PRIVACY_MODE:
        case RIL_REQUEST_CDMA_QUERY_PREFERRED_VOICE_PRIVACY_MODE:
        case RIL_REQUEST_CDMA_FLASH:
        case RIL_REQUEST_CDMA_BURST_DTMF:
        case RIL_REQUEST_CDMA_VALIDATE_AND_WRITE_AKEY:
        case RIL_REQUEST_CDMA_SEND_SMS:
        case RIL_REQUEST_CDMA_SMS_ACKNOWLEDGE:
        case RIL_REQUEST_CDMA_GET_BROADCAST_SMS_CONFIG:
        case RIL_REQUEST_CDMA_SET_BROADCAST_SMS_CONFIG:
        case RIL_REQUEST_CDMA_SMS_BROADCAST_ACTIVATION:
        case RIL_REQUEST_CDMA_SUBSCRIPTION:
        case RIL_REQUEST_CDMA_WRITE_SMS_TO_RUIM:
        case RIL_REQUEST_CDMA_DELETE_SMS_ON_RUIM:
        case RIL_REQUEST_CDMA_GET_SUBSCRIPTION_SOURCE:
        // The cell record has another layout there
        case RIL_REQUEST_GET_CELL_INFO_LIST:
        case RIL_REQUEST_SET_UNSOL_CELL_INFO_LIST_RATE:
            known = false;
    }
    if (!known && request != RIL_REQUEST_SHUTDOWN) {
        sEnv->OnRequestComplete(t, RIL_E_REQUEST_NOT_SUPPORTED, nullptr, 0);
        return;
    }

    Request* r = new Request;
    r->token = t;
    r->request = r->mtkRequest = request;
    r->proxy = request < (int) sizeof(kProxy) ? kProxy[request] : 0;

    switch (request) {
        case RIL_REQUEST_RADIO_POWER:
            setRadioPower(r, len >= sizeof(int) && *static_cast<int*>(data) > 0);
            break;
        case RIL_REQUEST_SHUTDOWN:
            setRadioPower(r, false);
            break;
        case RIL_REQUEST_DEVICE_IDENTITY:
            // Not in the stock RIL: ask for the IMEI, then for the IMEISV (see onRequestComplete)
            r->mtkRequest = RIL_REQUEST_GET_IMEI;
            r->proxy = kProxy[RIL_REQUEST_GET_IMEI];
            break;

        case RIL_REQUEST_DIAL: {
            struct { RIL_Dial dial; RIL_UUS_Info uus; } d = {};
            memcpy(&d.dial, data, len < sizeof(d.dial) ? len : sizeof(d.dial));
            d.dial.address = r->args.dup(d.dial.address);
            RIL_UUS_Info* uus = d.dial.uusInfo;
            if (uus != nullptr) {
                d.uus = *uus;
                std::string s(uus->uusData ? uus->uusData : "", uus->uusData ? uus->uusLength : 0);
                d.uus.uusData = r->args.dup(s.c_str());
            }
            setBytes(r, &d, sizeof(d));
            RIL_Dial* copy = static_cast<RIL_Dial*>(r->data);
            if (uus != nullptr)
                copy->uusInfo = reinterpret_cast<RIL_UUS_Info*>(copy + 1);
            r->len = sizeof(RIL_Dial);
            break;
        }
        case RIL_REQUEST_SIM_IO: {
            RIL_SIM_IO_v6 io = *static_cast<RIL_SIM_IO_v6*>(data);
            io.path = r->args.dup(io.path);
            io.data = r->args.dup(io.data);
            io.pin2 = r->args.dup(io.pin2);
            io.aidPtr = r->args.dup(io.aidPtr);
            setBytes(r, &io, sizeof(io));
            break;
        }
        case RIL_REQUEST_QUERY_CALL_FORWARD_STATUS:
        case RIL_REQUEST_SET_CALL_FORWARD: {
            RIL_CallForwardInfo cf = *static_cast<RIL_CallForwardInfo*>(data);
            cf.number = r->args.dup(cf.number);
            setBytes(r, &cf, sizeof(cf));
            break;
        }
        case RIL_REQUEST_WRITE_SMS_TO_SIM: {
            RIL_SMS_WriteArgs sms = *static_cast<RIL_SMS_WriteArgs*>(data);
            sms.pdu = r->args.dup(sms.pdu);
            sms.smsc = r->args.dup(sms.smsc);
            setBytes(r, &sms, sizeof(sms));
            break;
        }
        case RIL_REQUEST_GSM_SET_BROADCAST_SMS_CONFIG: {
            // Array of pointers: put the records behind it
            size_t n = len / sizeof(void*);
            RIL_GSM_BroadcastSmsConfigInfo** in = static_cast<RIL_GSM_BroadcastSmsConfigInfo**>(data);
            std::vector<char> b(len + n * sizeof(**in));
            for (size_t i = 0; i < n; i++)
                memcpy(&b[len + i * sizeof(**in)], in[i], sizeof(**in));
            setBytes(r, b.data(), b.size());
            for (size_t i = 0; i < n && r->data != nullptr; i++)
                static_cast<void**>(r->data)[i] = static_cast<char*>(r->data) + len + i * sizeof(**in);
            r->len = len;
            break;
        }
        case RIL_REQUEST_SET_INITIAL_ATTACH_APN: {
            RIL_InitialAttachApn a = *static_cast<RIL_InitialAttachApn*>(data);
            a.apn = r->args.dup(a.apn);
            a.protocol = r->args.dup(a.protocol);
            a.username = r->args.dup(a.username);
            a.password = r->args.dup(a.password);
            setBytes(r, &a, sizeof(a));
            break;
        }
        case RIL_REQUEST_SETUP_DATA_CALL: {
            // MediaTek wants the connection number as 8th string
            size_t n = len / sizeof(char*);
            std::vector<const char*> v(static_cast<char**>(data), static_cast<char**>(data) + n);
            v.resize(7);
            v.push_back("1");
            setStrings(r, v.data(), v.size() * sizeof(char*));
            break;
        }

        case RIL_REQUEST_DTMF:
        case RIL_REQUEST_DTMF_START:
        case RIL_REQUEST_SEND_USSD:
        case RIL_REQUEST_SET_NETWORK_SELECTION_MANUAL:
        case RIL_REQUEST_STK_SET_PROFILE:
        case RIL_REQUEST_STK_SEND_ENVELOPE_COMMAND:
        case RIL_REQUEST_STK_SEND_TERMINAL_RESPONSE:
        case RIL_REQUEST_STK_SEND_ENVELOPE_WITH_STATUS:
        case RIL_REQUEST_SET_SMSC_ADDRESS:
        case RIL_REQUEST_ISIM_AUTHENTICATION:
            setString(r, data);
            break;

        case RIL_REQUEST_ENTER_SIM_PIN:
        case RIL_REQUEST_ENTER_SIM_PUK:
        case RIL_REQUEST_ENTER_SIM_PIN2:
        case RIL_REQUEST_ENTER_SIM_PUK2:
        case RIL_REQUEST_CHANGE_SIM_PIN:
        case RIL_REQUEST_CHANGE_SIM_PIN2:
        case RIL_REQUEST_ENTER_NETWORK_DEPERSONALIZATION:
        case RIL_REQUEST_SEND_SMS:
        case RIL_REQUEST_SEND_SMS_EXPECT_MORE:
        case RIL_REQUEST_DEACTIVATE_DATA_CALL:
        case RIL_REQUEST_QUERY_FACILITY_LOCK:
        case RIL_REQUEST_SET_FACILITY_LOCK:
        case RIL_REQUEST_CHANGE_BARRING_PASSWORD:
        case RIL_REQUEST_OEM_HOOK_STRINGS:
        case RIL_REQUEST_ACKNOWLEDGE_INCOMING_GSM_SMS_WITH_PDU:
            setStrings(r, data, len);
            break;

        case RIL_REQUEST_GET_IMSI:
            break;  // the application id is new, the stock RIL takes no data
        default:
            setBytes(r, data, len);  // numbers, raw bytes or nothing
    }
    submit(r);
}

// ---- responses ----

// MediaTek returns names in UCS-2 as "uCs2" + hex digits
std::string decodeName(const char* s) {
    if (s == nullptr) return "";
    if (strncmp(s, "uCs2", 4) != 0) return s;
    std::string out;
    unsigned c;
    for (s += 4; strlen(s) >= 4 && sscanf(s, "%4x", &c) == 1; s += 4) {
        if (c < 0x80) {
            out += (char) c;
        } else if (c < 0x800) {
            out += (char) (0xC0 | c >> 6);
            out += (char) (0x80 | (c & 0x3F));
        } else {
            out += (char) (0xE0 | c >> 12);
            out += (char) (0x80 | (c >> 6 & 0x3F));
            out += (char) (0x80 | (c & 0x3F));
        }
    }
    return out;
}

// Name rows: long name, short name, numeric code, ...; use the code when there is no name
void fixNames(std::string* longName, std::string* shortName, const char* numeric) {
    if (longName->empty()) *longName = *shortName;
    if (longName->empty() && numeric != nullptr) *longName = numeric;
    if (shortName->empty()) *shortName = *longName;
}

RIL_SignalStrength_v8 convertSignal(const void* data, size_t len) {
    // Only the GSM/WCDMA part is standard: the CDMA fields hold MediaTek values
    RIL_SignalStrength_v8 s;
    memset(&s, 0xFF, sizeof(s));
    s.GW_SignalStrength.signalStrength = 99;
    s.GW_SignalStrength.bitErrorRate = 99;
    memcpy(&s.GW_SignalStrength, data,
           len < sizeof(s.GW_SignalStrength) ? len : sizeof(s.GW_SignalStrength));
    s.LTE_SignalStrength.signalStrength = 99;
    s.LTE_SignalStrength.rsrp = INT_MAX;
    s.LTE_SignalStrength.rsrq = INT_MAX;
    s.LTE_SignalStrength.rssnr = INT_MAX;
    s.LTE_SignalStrength.cqi = INT_MAX;
    s.LTE_SignalStrength.timingAdvance = INT_MAX;
    return s;
}

// The newest form, so that the length alone cannot be taken for another version
std::vector<RIL_Data_Call_Response_v11> convertDataCalls(const void* data, size_t len) {
    const RIL_Data_Call_Response_v6* in = static_cast<const RIL_Data_Call_Response_v6*>(data);
    std::vector<RIL_Data_Call_Response_v11> out(data ? len / sizeof(*in) : 0);
    for (size_t i = 0; i < out.size(); i++) {
        memset(&out[i], 0, sizeof(out[i]));
        memcpy(&out[i], &in[i], sizeof(in[i]));
    }
    return out;
}

void completeStrings(RIL_Token t, RIL_Errno e, const std::vector<const char*>& v) {
    sEnv->OnRequestComplete(t, e, const_cast<char**>(v.data()), v.size() * sizeof(char*));
}

void onUnsolicitedResponse(int event, const void* data, size_t len, int rilId);

void onRequestComplete(RIL_Token t, RIL_Errno e, void* data, size_t len) {
    Request* r = static_cast<Request*>(t);
    RIL_Token real = r->token;
    int request = r->request;
    if (request == RIL_REQUEST_DEVICE_IDENTITY) {
        const char* id = e == RIL_E_SUCCESS ? static_cast<const char*>(data) : nullptr;
        if (r->mtkRequest == RIL_REQUEST_GET_IMEI && id != nullptr) {
            Request* sv = new Request;
            sv->token = real;
            sv->request = request;
            sv->mtkRequest = RIL_REQUEST_GET_IMEISV;
            sv->proxy = kProxy[RIL_REQUEST_GET_IMEISV];
            sv->args.dup(id);
            submit(sv);
        } else if (r->mtkRequest == RIL_REQUEST_GET_IMEISV) {
            // IMEI, IMEISV, ESN, MEID
            const char* ids[] = {r->args.strings[0], id, nullptr, nullptr};
            sEnv->OnRequestComplete(real, RIL_E_SUCCESS, ids, sizeof(ids));
        } else {
            sEnv->OnRequestComplete(real, RIL_E_GENERIC_FAILURE, nullptr, 0);
        }
        delete r;
        return;
    }
    delete r;
    if (real == nullptr) {
        if (e != RIL_E_SUCCESS) RLOGW("internal request failed: %d", e);
        return;
    }
    if (e > RIL_E_NO_RESOURCES && e != RIL_E_CANCELLED) e = RIL_E_GENERIC_FAILURE;  // MediaTek codes

    char** str = static_cast<char**>(data);
    size_t n = data ? len / sizeof(char*) : 0;
    switch (request) {
        case RIL_REQUEST_RADIO_POWER:
        case RIL_REQUEST_SHUTDOWN:
            sEnv->OnRequestComplete(real, e, nullptr, 0);
            // The stock RIL reports no change when its own state stays "SIM absent"
            onUnsolicitedResponse(RIL_UNSOL_RESPONSE_RADIO_STATE_CHANGED, nullptr, 0, 0);
            return;
        case RIL_REQUEST_GET_SIM_STATUS:
            if (data != nullptr) {
                RIL_CardStatus_v6 c = {};
                memcpy(&c, data, len < sizeof(c) ? len : sizeof(c));
                if (c.num_applications < 0 || c.num_applications > RIL_CARD_MAX_APPS)
                    c.num_applications = 0;
                if (c.gsm_umts_subscription_app_index >= c.num_applications)
                    c.gsm_umts_subscription_app_index = -1;
                if (c.cdma_subscription_app_index >= c.num_applications)
                    c.cdma_subscription_app_index = -1;
                if (c.ims_subscription_app_index >= c.num_applications)
                    c.ims_subscription_app_index = -1;
                sEnv->OnRequestComplete(real, e, &c, sizeof(c));
                return;
            }
            break;
        case RIL_REQUEST_SIGNAL_STRENGTH:
            if (data != nullptr) {
                RIL_SignalStrength_v8 s = convertSignal(data, len);
                sEnv->OnRequestComplete(real, e, &s, sizeof(s));
                return;
            }
            break;
        case RIL_REQUEST_SETUP_DATA_CALL:
        case RIL_REQUEST_DATA_CALL_LIST: {
            auto calls = convertDataCalls(data, len);
            sEnv->OnRequestComplete(real, e, calls.empty() ? nullptr : calls.data(),
                                    calls.size() * sizeof(calls[0]));
            return;
        }
        case RIL_REQUEST_VOICE_REGISTRATION_STATE:
        case RIL_REQUEST_DATA_REGISTRATION_STATE:
            if (n > 0) {
                std::vector<const char*> v(str, str + n);
                v.resize(request == RIL_REQUEST_VOICE_REGISTRATION_STATE ? 15 : 11);
                completeStrings(real, e, v);
                return;
            }
            break;
        case RIL_REQUEST_OPERATOR:
            if (n >= 3) {
                std::string l = decodeName(str[0]), s = decodeName(str[1]);
                if (str[2] != nullptr) fixNames(&l, &s, str[2]);
                completeStrings(real, e, {l.c_str(), s.c_str(), str[2]});
                return;
            }
            break;
        case RIL_REQUEST_QUERY_AVAILABLE_NETWORKS:
            // MediaTek adds the access technology as 5th column
            if (n > 0 && n % 5 == 0) {
                std::vector<std::string> names(n / 5 * 2);
                std::vector<const char*> v;
                for (size_t i = 0; i < n / 5; i++) {
                    std::string &l = names[2 * i], &s = names[2 * i + 1];
                    l = decodeName(str[5 * i]);
                    s = decodeName(str[5 * i + 1]);
                    fixNames(&l, &s, str[5 * i + 2]);
                    v.insert(v.end(), {l.c_str(), s.c_str(), str[5 * i + 2], str[5 * i + 3]});
                }
                completeStrings(real, e, v);
                return;
            }
            break;
    }
    sEnv->OnRequestComplete(real, e, data, len);
}

RIL_RadioState onStateRequest() {
    // Older RILs report the SIM state here too: everything above "unavailable" is on
    if (sMtk == nullptr) return RADIO_STATE_UNAVAILABLE;  // still in RIL_Init
    // MediaTek's takes the SIM slot and, if wanted, where to store the SIM state
    auto get = reinterpret_cast<int (*)(int, int*)>(sMtk->onStateRequest);
    int state = get(0, nullptr);
    if (state != RADIO_STATE_UNAVAILABLE && !sRadioOn) return RADIO_STATE_OFF;
    return state > RADIO_STATE_UNAVAILABLE ? RADIO_STATE_ON : (RIL_RadioState) state;
}

void onUnsolicitedResponse(int event, const void* data, size_t len, int /* rilId */) {
    switch (event) {
        case RIL_UNSOL_RESPONSE_RADIO_STATE_CHANGED:
            if (onStateRequest() == RADIO_STATE_ON) {
                sendLocal(MTK_REQUEST_SET_GPRS_TRANSFER_TYPE, 4, {1});
                sendLocal(MTK_REQUEST_SET_GPRS_CONNECT_TYPE, 4, {1});
            }
            break;
        case RIL_UNSOL_SIGNAL_STRENGTH:
            if (data != nullptr) {
                RIL_SignalStrength_v8 s = convertSignal(data, len);
                sEnv->OnUnsolicitedResponse(event, &s, sizeof(s));
            }
            return;
        case RIL_UNSOL_DATA_CALL_LIST_CHANGED: {
            auto calls = convertDataCalls(data, len);
            sEnv->OnUnsolicitedResponse(event, calls.data(), calls.size() * sizeof(calls[0]));
            return;
        }
        case RIL_UNSOL_CELL_INFO_LIST:
            return;

        case MTK_UNSOL_INCOMING_CALL_INDICATION: {
            // The modem only rings after the call has been accepted for presentation
            char* const* s = static_cast<char* const*>(data);
            if (len >= 5 * sizeof(char*) && s[0] != nullptr && s[4] != nullptr)
                sendLocal(MTK_REQUEST_SET_CALL_INDICATION, PROXY_URC_REPLY,
                          {0, atoi(s[0]), atoi(s[4])});
            event = RIL_UNSOL_RESPONSE_CALL_STATE_CHANGED;
            break;
        }
        case MTK_UNSOL_CALL_PROGRESS_INFO:
            event = RIL_UNSOL_RESPONSE_CALL_STATE_CHANGED;
            break;
        case MTK_UNSOL_PS_NETWORK_STATE_CHANGED:
            event = RIL_UNSOL_RESPONSE_VOICE_NETWORK_STATE_CHANGED;
            break;
        case MTK_UNSOL_SIM_INSERTED_STATUS:
        case MTK_UNSOL_SIM_MISSING:
        case MTK_UNSOL_SIM_PLUG_OUT:
        case MTK_UNSOL_SIM_PLUG_IN:
            event = RIL_UNSOL_RESPONSE_SIM_STATUS_CHANGED;
            break;
        default:
            if (event >= MTK_UNSOL_FIRST) {
                RLOGD("MediaTek event %d ignored", event);
                return;
            }
    }
    switch (event) {
        case RIL_UNSOL_RESPONSE_CALL_STATE_CHANGED:
        case RIL_UNSOL_RESPONSE_VOICE_NETWORK_STATE_CHANGED:
        case RIL_UNSOL_RESPONSE_SIM_STATUS_CHANGED:
            data = nullptr;  // these carry nothing in AOSP
            len = 0;
    }
    sEnv->OnUnsolicitedResponse(event, data, len);
}

struct Timed {
    RIL_TimedCallback callback;
    void* param;
    int proxy;
};

void timedToProxy(void* param) {
    Timed* t = static_cast<Timed*>(param);
    enqueue(t->proxy, Work{nullptr, t->callback, t->param});
    delete t;
}

void requestTimedCallback(RIL_TimedCallback cb, void* param, const struct timeval* delay) {
    sEnv->RequestTimedCallback(cb, param, delay);
}

int queryMyChannelId(RIL_Token t) { return static_cast<Request*>(t)->proxy; }

int supports(int request) { return request > 0 && request < (int) sizeof(kProxy); }

void onCancel(RIL_Token /* t */) {}

const char* getVersion() { return sMtk->getVersion ? sMtk->getVersion() : "mtk-ril"; }

}  // namespace

// ---- what mtk-ril.so links against ----

extern "C" {

int s_THERMAL_fd = -1;

void RIL_onRequestComplete(RIL_Token t, RIL_Errno e, void* data, size_t len) {
    onRequestComplete(t, e, data, len);
}

void RIL_onUnsolicitedResponse(int event, const void* data, size_t len, int rilId) {
    onUnsolicitedResponse(event, data, len, rilId);
}

void RIL_requestProxyTimedCallback(RIL_TimedCallback cb, void* param, const struct timeval* delay,
                                   int proxy) {
    if (delay == nullptr || (delay->tv_sec == 0 && delay->tv_usec == 0)) {
        enqueue(proxy, Work{nullptr, cb, param});
        return;
    }
    sEnv->RequestTimedCallback(timedToProxy, new Timed{cb, param, proxy}, delay);
}

int RIL_queryMyProxyIdByThread() { return currentProxy(); }

const char* requestToString(int request) {
    static __thread char name[24];
    snprintf(name, sizeof(name), "REQUEST_%d", request);
    return name;
}

const char* proxyIdToString(int proxy) {
    static __thread char name[24];
    snprintf(name, sizeof(name), "RIL_PROXY_%d", proxy);
    return name;
}

// Used by the stock thermal and test services only
void issueLocalRequestForResponse(int request, void* /* data */, int /* len */, int /* rilId */) {
    RLOGW("local request %d ignored", request);
}

const RIL_RadioFunctions* RIL_Init(const struct RIL_Env* env, int argc, char** argv) {
    static const MtkEnv mtkEnv = {
        onRequestComplete, onUnsolicitedResponse, requestTimedCallback,
        RIL_requestProxyTimedCallback, queryMyChannelId, RIL_queryMyProxyIdByThread,
    };
    sEnv = env;

    void* lib = dlopen(VENDOR_RIL, RTLD_NOW);
    if (lib == nullptr) {
        RLOGE("cannot load the vendor RIL: %s", dlerror());
        return nullptr;
    }
    auto init = reinterpret_cast<const RIL_RadioFunctions* (*)(const MtkEnv*, int, char**)>(
            dlsym(lib, "RIL_Init"));
    if (init == nullptr) {
        RLOGE("no RIL_Init in the vendor RIL");
        return nullptr;
    }
    if (!startProxies()) return nullptr;

    // rild adds "-c <client>", which the stock RIL refuses
    static std::vector<char*> args;
    for (int i = 0; i < argc; i++) {
        if (i > 0 && strcmp(argv[i], "-c") == 0) {
            i++;
            continue;
        }
        args.push_back(argv[i]);
    }
    int count = args.size();
    args.push_back(nullptr);

    sMtk = init(&mtkEnv, count, args.data());
    if (sMtk == nullptr) {
        RLOGE("the vendor RIL did not start");
        return nullptr;
    }
    RLOGI("vendor RIL started, version %d: %s", sMtk->version, getVersion());

    sFuncs.version = sMtk->version;
    sFuncs.onRequest = onRequest;
    sFuncs.onStateRequest = onStateRequest;
    sFuncs.supports = supports;
    sFuncs.onCancel = onCancel;
    sFuncs.getVersion = getVersion;
    return &sFuncs;
}

}  // extern "C"
