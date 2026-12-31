"""Fail builds for version drift, unpublished inputs, or accidental private files."""
from pathlib import Path
import json, os, re, xml.etree.ElementTree as ET
ROOT = Path(__file__).resolve().parents[1]

def main():
    version = (ROOT/'VERSION').read_text(encoding='utf-8').strip()
    assert re.fullmatch(r'\d+\.\d+\.\d+',version), 'Invalid VERSION'
    for name in ['src/native/ThresholdCrawlNative.cpp','mod/Scripts/main.lua','src/installer/Core.cs']:
        assert version in (ROOT/name).read_text(encoding='utf-8'), 'Runtime version drift: '+name
    for name in ['src/native/Version.rc','src/installer/AssemblyInfo.cs','src/installer/app.manifest','signpath/native.xml','signpath/installer.xml']:
        assert version+'.0' in (ROOT/name).read_text(encoding='utf-8'), 'Product version drift: '+name
    for name in ['src/installer/app.manifest','signpath/native.xml','signpath/installer.xml']:
        ET.parse(ROOT/name)
    spec=json.loads((ROOT/'src/native/patches.json').read_text(encoding='utf-8'))
    assert len(spec)==9
    guards=re.findall(r'\{0x[0-9a-fA-F]+,\s*\{[^}]+\},\s*\d+\}',(ROOT/'src/native/NativeGuards.inc').read_text(encoding='utf-8'))
    assert len(guards)==20
    blocked_suffixes={'.exe','.dll','.zip','.pfx','.p12','.key','.sav','.log','.obj','.lib','.exp'}
    for folder, dirs, files in os.walk(ROOT):
        dirs[:]=[d for d in dirs if d not in {'.git','.build','dist','.venv','__pycache__'}]
        for name in files:
            p=Path(folder)/name
            assert p.suffix.lower() not in blocked_suffixes,'Unreviewed binary/private input: '+str(p.relative_to(ROOT))
            s=p.read_text(encoding='utf-8')
            assert not re.search(r'[A-Za-z]:[\\/](?:Users|SteamLibrary)[\\/]',s), 'Local absolute path in '+str(p.relative_to(ROOT))
            assert not re.search(r'(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{30,}|-----BEGIN (?:RSA |EC )?PRIVATE KEY-----)',s), 'Potential credential in '+str(p.relative_to(ROOT))
    print('PASS source-only repository, nine patches/20 guards, metadata versions and no local paths/credential patterns.')

if __name__=='__main__':
    main()
