from pathlib import Path
import hashlib, json, zipfile
ROOT = Path(__file__).resolve().parents[1]

def check_payload(payload, native, lua, dep):
    expected = set(dep['files']) | {'ue4ss/Mods/ThresholdCrawl/Scripts/main.lua', 'ue4ss/Mods/ThresholdCrawl/Scripts/ThresholdCrawlNative.dll'}
    with zipfile.ZipFile(payload) as z:
        if set(z.namelist()) != expected or len(z.namelist()) != len(expected):
            raise ValueError('Payload whitelist or duplicate entry mismatch.')
        for name, expected_hash in dep['files'].items():
            if hashlib.sha256(z.read(name)).hexdigest() != expected_hash:
                raise ValueError('Changed upstream file: ' + name)
        if z.read('ue4ss/Mods/ThresholdCrawl/Scripts/ThresholdCrawlNative.dll') != native:
            raise ValueError('Packaged native helper differs from selected DLL.')
        if z.read('ue4ss/Mods/ThresholdCrawl/Scripts/main.lua') != lua:
            raise ValueError('Packaged bootstrap differs from source.')

if __name__ == '__main__':
    dep = json.loads((ROOT / 'dependencies/ue4ss.json').read_text(encoding='utf-8'))
    check_payload(ROOT / '.build/ThresholdCrawlPayload.zip', (ROOT / 'dist/ThresholdCrawlNative.dll').read_bytes(), (ROOT / 'mod/Scripts/main.lua').read_bytes(), dep)
    print('PASS exact payload whitelist, selected DLL/bootstrap and unchanged pinned upstream files.')
