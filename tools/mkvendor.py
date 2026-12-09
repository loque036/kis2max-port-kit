#!/usr/bin/env python3
"""Build vendor/zte/v815w from the stock Kis II Max system (KitKat 4.4.2, KK1.MP6).

Usage: mkvendor.py <stock system dir> <android source root> <vendor out dir>

1. Seed list: proprietary-files.txt (the Micromax A102 list from TestMT6572, mapped to the names the
   Kis uses, plus the Kis-only HALs).
2. Adds every shared library a seeded blob needs (DT_NEEDED, recursively) that the Android source does
   not build itself, so nothing is left unresolved at runtime.
3. Copies the files and writes v815w-vendor.mk, BoardConfigVendor.mk and proprietary-files-full.txt.
"""
import os
import re
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
# Stock libraries the (TestMT6572) source links against: written as prebuilt modules in Android.mk.
MODULE_LIBS = {'lib/libdpframework.so'}


def needed(path):
    """DT_NEEDED entries of a 32-bit little-endian ELF, [] for anything else."""
    try:
        d = open(path, 'rb').read()
    except OSError:
        return []
    if d[:4] != b'\x7fELF' or d[4] != 1:
        return []
    e_phoff, = struct.unpack_from('<I', d, 28)
    e_phentsize, e_phnum = struct.unpack_from('<HH', d, 42)
    loads, dyn = [], None
    for i in range(e_phnum):
        p_type, p_offset, p_vaddr, _, p_filesz, _, _, _ = struct.unpack_from('<8I', d, e_phoff + i * e_phentsize)
        if p_type == 1:
            loads.append((p_vaddr, p_offset, p_filesz))
        elif p_type == 2:
            dyn = (p_offset, p_filesz)
    if not dyn:
        return []

    def v2o(v):
        for va, off, sz in loads:
            if va <= v < va + sz:
                return v - va + off
        return None
    ents, strtab = [], None
    for i in range(0, dyn[1], 8):
        tag, val = struct.unpack_from('<iI', d, dyn[0] + i)
        if tag == 0:
            break
        if tag == 1:
            ents.append(val)
        elif tag == 5:
            strtab = v2o(val)
    out = []
    for off in ents:
        end = d.index(b'\0', strtab + off)
        out.append(d[strtab + off:end].decode())
    return out


def source_modules(root):
    """Module names the Android tree builds (LOCAL_MODULE / Android.bp name)."""
    mods = set()
    pat_mk = re.compile(r'^\s*LOCAL_MODULE\s*:?=\s*(\S+)', re.M)
    pat_bp = re.compile(r'^\s*name\s*:\s*"([^"]+)"', re.M)
    skip = {'.repo', 'out', 'prebuilts', 'vendor', 'device', 'reference', 'cts', 'developers', 'docs'}
    for top in sorted(os.listdir(root)):
        if top in skip or not os.path.isdir(os.path.join(root, top)):
            continue
        for dp, dns, fns in os.walk(os.path.join(root, top)):
            dns[:] = [x for x in dns if x not in ('.git', 'tests', 'test')]
            for fn in fns:
                if fn in ('Android.mk', 'Android.bp'):
                    try:
                        t = open(os.path.join(dp, fn), errors='replace').read()
                    except OSError:
                        continue
                    mods.update(pat_mk.findall(t) if fn == 'Android.mk' else pat_bp.findall(t))
    return mods


def main(system, src, out):
    seed = []
    for line in open(os.path.join(HERE, '..', 'proprietary-files.txt')):
        line = line.split('#', 1)[0].strip()
        if line:
            seed.append(line)
    missing = [f for f in seed if not os.path.lexists(os.path.join(system, f.split(':')[0]))]
    if missing:
        sys.exit('not in the stock system: ' + ', '.join(missing))
    mods = source_modules(src)
    # built from source here even though no LOCAL_MODULE says so literally (generated names)
    mods |= {'libc', 'libm', 'libdl', 'libstdc++', 'liblog', 'libcutils', 'libutils', 'libbinder'}
    files = {f.split(':')[0]: f.split(':')[-1] for f in seed}
    queue = list(files)
    added = []
    while queue:
        f = queue.pop()
        for lib in needed(os.path.join(system, f)):
            rel = 'lib/' + lib
            if rel in files or lib[:-3] in mods:
                continue
            if not os.path.exists(os.path.join(system, rel)):
                print('warning: %s needs %s, which the stock system does not have' % (f, lib))
                continue
            files[rel] = rel
            added.append(rel)
            queue.append(rel)
    prop = os.path.join(out, 'proprietary')
    modp = os.path.join(out, 'proprietary-modules')
    for d in (prop, modp):
        if os.path.isdir(d):
            shutil.rmtree(d)
    for s, dst in sorted(files.items()):
        # source modules link against these, so they are prebuilt modules, not plain copies
        base = os.path.join(modp if dst in MODULE_LIBS else prop)
        o = os.path.join(base, dst)
        os.makedirs(os.path.dirname(o), exist_ok=True)
        if os.path.islink(os.path.join(system, s)):
            os.symlink(os.readlink(os.path.join(system, s)), o)
        else:
            shutil.copy2(os.path.join(system, s), o)
    with open(os.path.join(out, 'proprietary-files-full.txt'), 'w') as fp:
        fp.write('# generated by device/zte/v815w/tools/mkvendor.py: seed list + libraries the seed needs\n')
        for s, dst in sorted(files.items()):
            fp.write((s if s == dst else s + ':' + dst) + ('  # needed' if s in added else '') + '\n')
    with open(os.path.join(out, 'v815w-vendor.mk'), 'w') as fp:
        fp.write('# Generated by device/zte/v815w/tools/mkvendor.py from the stock ZTE Kis II Max system.\n')
        for top in ('bin', 'etc', 'lib', 'vendor', 'xbin'):
            if os.path.isdir(os.path.join(prop, top)):
                fp.write('PRODUCT_COPY_FILES += $(call find-copy-subdir-files,*,vendor/zte/v815w/proprietary/%s,system/%s)\n\n'
                         % (top, top))
    with open(os.path.join(out, 'Android.mk'), 'w') as fp:
        fp.write('# Generated by device/zte/v815w/tools/mkvendor.py: stock libraries that source modules link against.\n'
                 'LOCAL_PATH := $(call my-dir)\n\nifeq ($(TARGET_DEVICE),v815w)\n')
        for dst in sorted(MODULE_LIBS):
            if dst not in files.values():
                continue
            name = os.path.basename(dst)[:-3]
            fp.write('\ninclude $(CLEAR_VARS)\nLOCAL_MODULE := %s\nLOCAL_MODULE_OWNER := zte\n'
                     'LOCAL_SRC_FILES := proprietary-modules/%s\nLOCAL_MODULE_TAGS := optional\n'
                     'LOCAL_MODULE_SUFFIX := .so\nLOCAL_MODULE_CLASS := SHARED_LIBRARIES\n'
                     'LOCAL_MULTILIB := 32\ninclude $(BUILD_PREBUILT)\n' % (name, dst))
        fp.write('\nendif\n')
    open(os.path.join(out, 'BoardConfigVendor.mk'), 'w').write('# nothing device-specific yet\n')
    print('%d seed files, %d libraries added for their dependencies, %d total' % (len(seed), len(added), len(files)))


if __name__ == '__main__':
    main(*sys.argv[1:4])
