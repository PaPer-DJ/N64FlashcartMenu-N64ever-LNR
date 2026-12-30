#!/usr/bin/env bash
# Compile the original PNG writer on the host. Translate the two KSEG1
# addresses only. Exercise a frame straddling both ends of borrowed RAM.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
sed -n '/^#define PNG_BLOCK_MAX/,/^\/\* the screenshot button was tapped/{ /^\/\* the screenshot button was tapped/!p; }' src/boot/hook/hook.c |
  sed -E 's/\(0xA0000000u \| phys\)/(ram+phys)/g; s@^    uint8_t \*d = .*pw_cap.*@    uint8_t *d=(uint8_t*)bounce+pw_cap;@' >"$tmp/png.inc"
for direct in 0 1;do
    cc -Wno-int-to-pointer-cast -std=gnu11 -I "$tmp" -Wall -Wextra -Werror -O2 -g -fsanitize=address,undefined -no-pie -DSC64SS_CARD_DIRECT=$direct tests/png15_test.c -o "$tmp/png"
    (cd "$tmp" && ./png)
    python3 - "$tmp" "$direct" <<'PY'
import sys,pathlib,struct,zlib
for step in (2,4):
    b=(pathlib.Path(sys.argv[1])/f'{step}.png').read_bytes()
    assert b[:8]==b'\x89PNG\r\n\x1a\n'
    pos=8;data=b'';kind=None
    while pos<len(b):
        n,kind=struct.unpack_from('>I4s',b,pos)
        assert zlib.crc32(b[pos+4:pos+8+n])==struct.unpack_from('>I',b,pos+8+n)[0]
        if kind==b'IDAT':data+=b[pos+8:pos+8+n]
        pos+=12+n
    assert kind==b'IEND' and pos==len(b)
    rows=zlib.decompress(data)
    assert len(rows)==480*1921
    for y in range(480):
        pixel=bytes([y%256,37,98]) if step==4 else b'\xff\x00\x00'
        assert rows[y*1921:y*1921+1921]==b'\0'+pixel*640
    print('PNG direct',sys.argv[2],step*8,'bpp: 640x480, every chunk and pixel verified')
PY
done
