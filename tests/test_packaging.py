from pathlib import Path
import io, json, struct, sys, unittest, zipfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
from verify_pe_identity import same_image
from verify_payload import check_payload
from prepare_payload import write_zip

def unsigned_pe():
    data=bytearray(520);data[:2]=b'MZ';struct.pack_into('<I',data,0x3c,128)
    data[128:132]=b'PE\0\0';struct.pack_into('<H',data,148,240);struct.pack_into('<H',data,152,0x20b)
    data[490:494]=b'code';return bytes(data)

def signed_pe(original):
    data=bytearray(original);data+=b'\0'*((-len(data))%8)
    table=len(data);data+=b'certificate-data'
    struct.pack_into('<I',data,152+64,12345)
    struct.pack_into('<II',data,152+112+4*8,table,len(data)-table)
    return bytes(data)

class PackageTests(unittest.TestCase):
    def test_authenticode_only_changes(self):
        original=unsigned_pe();same_image(original,signed_pe(original))
    def test_code_change_refused(self):
        original=unsigned_pe();modified=bytearray(signed_pe(original));modified[490]^=1
        with self.assertRaises(ValueError):same_image(original,modified)
    def test_extra_overlay_refused(self):
        original=unsigned_pe()
        with self.assertRaises(ValueError):same_image(original,signed_pe(original)+b'payload')
    def test_missing_certificate_refused(self):
        original=unsigned_pe()
        with self.assertRaises(ValueError):same_image(original,original)
    def test_payload_rejects_extra_component(self):
        data=io.BytesIO()
        with zipfile.ZipFile(data,'w') as z:z.writestr('unexpected.dll',b'unexpected')
        data.seek(0)
        with self.assertRaises(ValueError):check_payload(data,b'native',b'lua',{'files':{}})
    def test_payload_rejects_changed_native(self):
        data=io.BytesIO()
        with zipfile.ZipFile(data,'w') as z:
            z.writestr('ue4ss/Mods/ThresholdCrawl/Scripts/main.lua',b'lua')
            z.writestr('ue4ss/Mods/ThresholdCrawl/Scripts/ThresholdCrawlNative.dll',b'wrong native')
        data.seek(0)
        with self.assertRaises(ValueError):check_payload(data,b'native',b'lua',{'files':{}})

if __name__=='__main__':unittest.main()
