"""CyInstaller owns GitHub-mode metadata, installed/portable payloads and Setup."""
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[2]

def build_release(entries,output,version,engine,portable_entries,previous=None):
    engine=Path(engine).resolve()
    pin=json.loads((ROOT/'.cyinstaller/engine.json').read_text(encoding='utf-8'))
    # A local trusted build is an explicit input, never a downloaded PATH helper.
    if not engine.is_file() or not engine.with_name('cyinstall-ui.exe').is_file():
        raise SystemExit('Provide cyinstall.exe and its matching cyinstall-ui.exe')
    for name,expected in pin['sha256'].items():
        if hashlib.sha256(engine.with_name(name).read_bytes()).hexdigest()!=expected:
            raise SystemExit('CyInstaller hash mismatch before execution: '+name)
    actual=subprocess.check_output([str(engine),'--version'],text=True).strip()
    if actual!=pin['version']:
        raise SystemExit('CyInstaller version mismatch: '+actual)
    stage=output/'cyinstaller-payload'
    release=output/'cyinstaller-release'
    if stage.exists() or release.exists():
        raise SystemExit('Use a fresh release output directory')
    stage.mkdir()
    portable_stage=output/'cyinstaller-portable-payload'
    if portable_stage.exists():raise SystemExit('Portable staging already exists')
    for folder,files in [(stage,entries),(portable_stage,portable_entries)]:
        for name,data in files.items():
            target=folder/name
            if not target.resolve().is_relative_to(folder.resolve()) or name.split('/')[0] in ('_cyinstall','_hooks','Data'):
                raise SystemExit('Invalid payload path: '+name)
            target.parent.mkdir(parents=True,exist_ok=True)
            target.write_bytes(data)
    manifest=ROOT/'.cyinstaller/cyinstaller.json'
    if json.loads(manifest.read_text(encoding='utf-8'))['signing']!={'mode':'github'}:
        raise SystemExit('This distribution requires explicit GitHub mode without a key')
    environment=os.environ.copy()
    for secret in ['CYINSTALLER_SIGNING_KEY','CYINSTALLER_ROTATE_FROM_KEY']:environment.pop(secret,None)
    subprocess.run([str(engine),'--json','manifest','validate',str(manifest)],check=True,env=environment)
    command=[str(engine),'--json','release','--manifest',str(manifest),'--changelog',str(ROOT/'CHANGELOG.md'),
             '--app-dir',str(stage),'--portable-app-dir',str(portable_stage),'--version',version,'--out',str(release),'--no-websetup']
    # The complete offline Setup/Portable ZIP is the first-install relay.
    if previous:command+=['--previous',str(Path(previous).resolve())]
    subprocess.run(command,check=True,env=environment)
    result=[]
    for path in sorted(release.iterdir()):
        if path.is_file() and path.name!='SHA256SUMS.txt':
            target=output/path.name
            if target.exists():raise SystemExit('Existing release asset: '+target.name)
            path.replace(target);result.append(target)
    return result
