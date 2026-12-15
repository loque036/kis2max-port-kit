#include <stdlib.h>

extern "C" {
 void _ZN7android11IDumpTunnel11asInterfaceERKNS_2spINS_7IBinderEEE(){}
 void _ZN7android11BufferQueueC1ERKNS_2spINS_19IGraphicBufferAllocEEE(){}
 void _ZN7android22IGraphicBufferConsumer10BufferItemC1Ev(){}
 // GraphicBufferAlloc was removed in Android 8; libMali only references it
 // next to the BufferQueue(sp<IGraphicBufferAlloc>) path, which is already stubbed.
 void _ZN7android18GraphicBufferAllocC1Ev(){}
 void _ZN7android9CallStackC1EPKci(char const*, int);
 void _ZN7android9CallStack6updateEii(int, int);

 void _ZN7android9CallStackC1EPKcii(char const* logtag, int ignoreDepth, int maxDepth){
  maxDepth = maxDepth-1;
  maxDepth = maxDepth+1;
  _ZN7android9CallStackC1EPKci(logtag, ignoreDepth);
  
 }

 void _ZN7android9CallStack6updateEiii(int ignoreDepth, int maxDepth, int tid){
  maxDepth = maxDepth-1;
  maxDepth = maxDepth+1; 
  _ZN7android9CallStack6updateEii(ignoreDepth, tid);
 }
}