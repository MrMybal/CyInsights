"""Extract the official pinned CyInstaller archive after SHA-256 verification."""
import argparse,hashlib,json,urllib.request
from pathlib import Path
from zipfile import ZipFile
ROOT=Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive',type=Path,help='Official archive downloaded in advance; works offline')
    p.add_argument('--output',type=Path,default=ROOT/'build/packaging-tools/CyInstaller')
    a=p.parse_args();pin=json.loads((ROOT/'.cyinstaller/engine.json').read_text(encoding='utf-8'))
    output=a.output.resolve()
    if not output.is_relative_to(ROOT/'build') or output==ROOT/'build':raise SystemExit('Choose an output within build/')
    archive=a.archive
    if not archive:
        archive=ROOT/'build/packaging-tools'/pin['archive']['file'];archive.parent.mkdir(parents=True,exist_ok=True)
        if not archive.exists():
            try:urllib.request.urlretrieve(pin['archive']['url'],archive)
            except Exception:raise SystemExit('Download unavailable: provide --archive from the official release. No credential is bundled.')
    if hashlib.sha256(archive.read_bytes()).hexdigest()!=pin['archive']['sha256']:raise SystemExit('Official CyInstaller archive hash mismatch')
    output.mkdir(parents=True,exist_ok=True)
    with ZipFile(archive) as z:
        for member in z.infolist():
            if not (output/member.filename).resolve().is_relative_to(output):raise SystemExit('Archive path escapes output')
        z.extractall(output)
    for name,expected in pin['sha256'].items():
        if hashlib.sha256((output/name).read_bytes()).hexdigest()!=expected:raise SystemExit('Extracted engine hash mismatch: '+name)
    print(output/'cyinstall.exe')
if __name__=='__main__':main()
