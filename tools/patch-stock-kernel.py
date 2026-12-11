#!/usr/bin/env python3
"""Patch the stock ZTE kernel (zImage, XZ) so the Wi-Fi hotspot survives Wi-Fi 6 clients.

usage: patch-stock-kernel.py <stock kernel> <output>

Wi-Fi 6 phones and laptops send information element 255 in their association request. The stock
driver's verify table (assocProcessRxAssocReqFrame) has an entry for 255 with a NULL handler and
calls it: the kernel jumps to address 0 and panics. The fix is one instruction at 0xc043eb18:
the "bne" that leads to the call becomes "b", so the call is always skipped. The kernel image is
decompressed, patched and recompressed into the same space in the zImage.
"""
import lzma, struct, sys

TEXT = 0xc0008000
FIX_ADDR = 0xc043eb18
OLD, NEW = bytes.fromhex("e5ffff1a"), bytes.fromhex("e5ffffea")  # bne / b (little-endian)

src, dst = sys.argv[1], sys.argv[2]
z = bytearray(open(src, "rb").read())

# the XZ stream of the kernel image: the one that decompresses to the kernel
start = 0
while True:
    start = z.find(b"\xfd7zXZ\x00", start)
    if start < 0:
        sys.exit("no XZ kernel image found")
    d = lzma.LZMADecompressor()
    try:
        image = d.decompress(bytes(z[start:]))
        if len(image) > 1000000:
            break
    except lzma.LZMAError:
        pass
    start += 1
end = len(z) - len(d.unused_data)          # end of the XZ stream
# a stream recompressed by this script is followed by zero padding
while z[end:end + 4] == b"\0\0\0\0":
    end += 4
# the zImage keeps the decompressed size in the 4 bytes after the stream
size_le = struct.pack("<I", len(image))
assert z[end:end + 4] == size_le, "decompressed size not found after the stream"

off = FIX_ADDR - TEXT
if image[off:off + 4] == NEW:
    sys.exit("already patched")
assert image[off:off + 4] == OLD, "unexpected instruction at 0x%x: %s" % (FIX_ADDR, image[off:off + 4].hex())
image = image[:off] + NEW + image[off + 4:]

# ARM BCJ + LZMA2 preset 6e, dict 32 MiB, CRC32 (the patched kernel tested on the phone, 2026-12-11)
filters = [{"id": lzma.FILTER_ARM},
           {"id": lzma.FILTER_LZMA2, "preset": 6 | lzma.PRESET_EXTREME, "dict_size": 32 << 20}]
xz = lzma.compress(image, format=lzma.FORMAT_XZ, check=lzma.CHECK_CRC32, filters=filters)
room = end - start
assert len(xz) <= room, "recompressed image is %d bytes, room for %d" % (len(xz), room)
# pad with XZ stream padding (zero bytes, a multiple of 4) so the size word stays where it was
pad = room - len(xz)
assert pad % 4 == 0, "padding of %d bytes is not a multiple of 4" % pad
z[start:end] = xz + b"\0" * pad
open(dst, "wb").write(z)
print("patched 0x%x, XZ %d -> %d bytes" % (FIX_ADDR, room, len(xz)))
