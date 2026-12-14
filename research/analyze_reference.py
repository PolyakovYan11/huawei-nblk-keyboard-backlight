#!/usr/bin/env python3
"""Locate read-only reverse-engineering evidence in Huawei 1.18 CAB content.
Pass extracted SystemFirmware.bin. No device access or firmware execution.
"""
import argparse
import hashlib
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument('firmware', type=Path)
args = parser.parse_args()
data = args.firmware.read_bytes()
marker = b'$_IFLASH_BIOSIMG'
pos = data.find(marker)
if pos < 0:
    raise SystemExit('BIOS image marker missing')
rom = data[pos+24:pos+24+0x800000]
if len(rom) != 0x800000 or rom[0x8000:0x8004] != b'H98A':
    raise SystemExit('Not the expected H98A reference image')
print('firmware sha256:', hashlib.sha256(data).hexdigest())
print('EC build:', rom[0x8000:0x8030].replace(b'\0', b' ').decode('ascii', 'replace').strip())
patterns = {
    'F3 handler candidate': bytes.fromhex('9002f4e004f0d394024002e4f0'),
    'saved level candidate': bytes.fromhex('9003fce0543f4ff0'),
    'PWM candidate': bytes.fromhex('efb40208901801e0c313'),
    'restore candidate': bytes.fromhex('9003fce0c4131354039002f4f0'),
}
for name, pattern in patterns.items():
    locations=[]
    i=0
    while (i := rom.find(pattern, i)) >= 0:
        locations.append(hex(i)); i += 1
    print(name + ':', ', '.join(locations) if locations else 'not found')
