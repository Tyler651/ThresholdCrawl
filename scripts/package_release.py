from pathlib import Path
import argparse, hashlib, json, os, subprocess
from prepare_payload import write_zip
ROOT = Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--state', choices=['unsigned','signed'], required=True)
    args = parser.parse_args()
    if args.state == 'signed':
        # Never stamp a signed label without checking both signatures first.
        subject = os.environ.get('SIGNPATH_EXPECTED_SUBJECT', '')
        if not subject:
            raise ValueError('Expected SignPath publisher subject is required.')
        for name in ['ThresholdCrawlNative.dll','ThresholdCrawl-Setup.exe']:
            subprocess.run(['powershell','-NoProfile','-File',str(ROOT/'scripts/verify-signature.ps1'),'-File',str(ROOT/'dist'/name),'-ExpectedSubject',subject],check=True)
    dist = ROOT / 'dist'
    write_zip(dist / 'ThresholdCrawl-Mod.zip', {'ue4ss/Mods/ThresholdCrawl/Scripts/main.lua': (ROOT/'mod/Scripts/main.lua').read_bytes(), 'ue4ss/Mods/ThresholdCrawl/Scripts/ThresholdCrawlNative.dll': (dist/'ThresholdCrawlNative.dll').read_bytes()})
    files = ['ThresholdCrawl-Setup.exe','ThresholdCrawlNative.dll','ThresholdCrawl-Mod.zip']
    hashes = {name: hashlib.sha256((dist/name).read_bytes()).hexdigest() for name in files}
    commit = os.environ.get('GITHUB_SHA')
    if not commit:
        result = subprocess.run(['git','rev-parse','HEAD'],cwd=ROOT,capture_output=True,text=True)
        commit = result.stdout.strip() if result.returncode == 0 else 'local-uncommitted'
    manifest = {'project':'ThresholdCrawl','version':(ROOT/'VERSION').read_text(encoding='utf-8').strip(),'source_commit':commit,'signature_state':args.state,'upstream':json.loads((ROOT/'dependencies/ue4ss.json').read_text(encoding='utf-8')),'sha256':hashes}
    (dist/'build-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    hashes['build-manifest.json'] = hashlib.sha256((dist/'build-manifest.json').read_bytes()).hexdigest()
    (dist/'SHA256SUMS.txt').write_text(''.join(value+'  '+name+'\n' for name,value in sorted(hashes.items())))
    print('Packaged',args.state,'release with current file hashes.')

if __name__ == '__main__':
    main()
