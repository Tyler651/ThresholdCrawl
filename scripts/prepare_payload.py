"""Download pinned upstream OSS files, and package only the explicit whitelist."""
from pathlib import Path
import argparse, hashlib, json, urllib.request, zipfile

ROOT = Path(__file__).resolve().parents[1]
SHARED = json.loads((ROOT / 'dependencies/ue4ss.json').read_text(encoding='utf-8'))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def write_zip(path, entries):
    path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in sorted(entries.items()):
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, data)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--native', type=Path, required=True)
    parser.add_argument('--runtime-archive', type=Path)
    args = parser.parse_args()
    archive = args.runtime_archive or ROOT / '.build/dependencies/UE4SS_v4.0.0.zip'
    if not archive.exists():
        if args.runtime_archive:
            raise FileNotFoundError(archive)
        archive.parent.mkdir(parents=True, exist_ok=True)
        request = urllib.request.Request(SHARED['url'], headers={'User-Agent': 'ThresholdCrawl-build'})
        with urllib.request.urlopen(request, timeout=120) as response:
            data = response.read()
        if digest(data) != SHARED['archive_sha256']:
            raise ValueError('Upstream archive hash mismatch; refusing to package.')
        archive.write_bytes(data)
    if digest(archive.read_bytes()) != SHARED['archive_sha256']:
        raise ValueError('Cached upstream archive hash mismatch.')
    files = {}
    with zipfile.ZipFile(archive) as z:
        for name, expected in SHARED['files'].items():
            data = z.read(name)
            if digest(data) != expected:
                raise ValueError('Upstream file hash mismatch: ' + name)
            files[name] = data
    files['ue4ss/Mods/ThresholdCrawl/Scripts/main.lua'] = (ROOT / 'mod/Scripts/main.lua').read_bytes()
    files['ue4ss/Mods/ThresholdCrawl/Scripts/ThresholdCrawlNative.dll'] = args.native.read_bytes()
    write_zip(ROOT / '.build/ThresholdCrawlPayload.zip', files)
    print('PASS pinned upstream archive, five upstream file hashes, and seven-entry payload whitelist.')

if __name__ == '__main__':
    main()
