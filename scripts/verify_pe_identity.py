"""Verify that signing changed only PE checksum, security directory and certificate table."""
from pathlib import Path
import argparse, struct

def parse(data):
    if len(data)<0x40 or data[:2]!=b'MZ':
        raise ValueError('Not a PE file.')
    offset=struct.unpack_from('<I',data,0x3c)[0]
    if offset+24>len(data) or data[offset:offset+4]!=b'PE\0\0':
        raise ValueError('Invalid PE signature.')
    optional=offset+24
    optional_size=struct.unpack_from('<H',data,offset+20)[0]
    if optional_size<152 or optional+optional_size>len(data):
        raise ValueError('Invalid optional header.')
    magic=struct.unpack_from('<H',data,optional)[0]
    if magic!=0x20b:
        raise ValueError('Only the project\'s x64 PE32+ files are supported.')
    checksum=optional+64
    security=optional+112+4*8
    table,size=struct.unpack_from('<II',data,security)
    if bool(table)!=bool(size):
        raise ValueError('Inconsistent certificate table.')
    if table and (table%8 or table<optional+optional_size or size<8 or table+size!=len(data)):
        raise ValueError('Certificate must be aligned and at the end of the signed file.')
    return checksum,security,table,size

def same_image(unsigned,signed):
    uc,us,ut,uz=parse(unsigned)
    sc,ss,st,sz=parse(signed)
    if ut or uz or not st or not sz or uc!=sc or us!=ss:
        raise ValueError('Expected unsigned input and signed output with identical headers.')
    left=bytearray(unsigned)
    right=bytearray(signed[:st])
    for data,c,s in [(left,uc,us),(right,sc,ss)]:
        data[c:c+4]=b'\0'*4
        data[s:s+8]=b'\0'*8
    pad=(-len(left))%8
    if bytes(right)!=bytes(left)+b'\0'*pad:
        raise ValueError('Signed executable code/resources differ from the built unsigned input.')

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('unsigned',type=Path);p.add_argument('signed',type=Path);a=p.parse_args()
    same_image(a.unsigned.read_bytes(),a.signed.read_bytes())
    print('PASS signed image matches built input outside Authenticode certificate/header fields.')
