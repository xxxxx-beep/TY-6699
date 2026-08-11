#!/usr/bin/env python3
"""Merge bootloader and firmware binaries into one flash image.

Usage: merge_bl_fw.py <bl.bin> <fw.bin> <out.bin> [pad_size]

The bootloader image is padded with 0xFF up to pad_size (default 64 KiB,
because the firmware is linked for 0x08010000 = 0x08000000 + 64K:
32K bootloader + 32K config EEPROM sectors), then the firmware image is
appended.
"""
import sys


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    bl_path, fw_path, out_path = sys.argv[1:4]
    pad = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0x10000

    with open(bl_path, 'rb') as f:
        bl = f.read()
    with open(fw_path, 'rb') as f:
        fw = f.read()

    if len(bl) > pad:
        sys.exit('error: bootloader is %d bytes, exceeds the %d byte BL region'
                 % (len(bl), pad))

    with open(out_path, 'wb') as f:
        f.write(bl + b'\xff' * (pad - len(bl)) + fw)

    print('BL: %8d bytes (0xFF-padded to %d)' % (len(bl), pad))
    print('FW: %8d bytes (appended at offset 0x%X)' % (len(fw), pad))
    print('-> %s: %d bytes total' % (out_path, pad + len(fw)))


if __name__ == '__main__':
    main()
