"""Exercise explicit migration from an existing trusted installer, without a key."""
import argparse, hashlib, json, os, shutil, subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP = 'mrmybal.cyinsights'

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('trusted-setup', 'next', 'engine', 'work'):
        parser.add_argument('--'+name, type=Path, required=True)
    parser.add_argument('--trusted-sha256', required=True)
    args = parser.parse_args()
    if hashlib.sha256(args.trusted_setup.read_bytes()).hexdigest() != args.trusted_sha256:
        raise SystemExit('Trusted recovery installer digest mismatch')
    work = args.work.resolve()
    if not work.is_relative_to(ROOT/'build') or work.exists():
        raise SystemExit('Choose a fresh fixture directory in build/')
    work.mkdir(parents=True)
    sandbox = work/'sandbox'
    env = {**os.environ, 'CYI_SANDBOX':str(sandbox),
           'CYI_RELEASES_DIR':str(work/'releases'), 'LOCALAPPDATA':str(sandbox/'LocalAppData')}
    update = json.loads((args.next/'update.json').read_text(encoding='utf-8'))
    release = work/'releases/MrMybal/CyInsights'/('v'+update['version'])
    release.mkdir(parents=True)
    for file in args.next.iterdir():
        if file.is_file():shutil.copyfile(file, release/file.name)
    passed = []
    def check(ok, text):
        if not ok:raise AssertionError(text)
        passed.append(text); print('PASS '+text, flush=True)
    def call(exe, *params, codes=(0,)):
        result = subprocess.run([str(exe), *map(str, params)], env=env,
                                capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=600)
        with (work/'events.jsonl').open('a', encoding='utf-8') as log:
            log.write(json.dumps({'args':list(map(str,params)), 'exit':result.returncode,
                                  'stdout':result.stdout, 'stderr':result.stderr})+'\n')
        check(result.returncode in codes, 'engine result '+str(result.returncode)+' for '+' '.join(map(str,params)))
    profile = sandbox/'LocalAppData/CyInsights'
    profile.mkdir(parents=True)
    (profile/'migration-sentinel.txt').write_text('preserved profile', encoding='utf-8')
    old = work/'trusted installation'
    call(args.trusted_setup.resolve(), '--silent', '--dir', old)
    receipt = sandbox/f'LocalAppData/CyInstaller/apps/{APP}/receipt.json'
    old_receipt = json.loads(receipt.read_text())
    check(old_receipt.get('signing', {}).get('mode', 'ed25519')=='ed25519'
          and old_receipt.get('publisher_key', '').startswith('ed25519:'), 'old engine creates an Ed25519 receipt')
    engine = args.engine.resolve()
    call(engine, '--json', 'config', '--app', APP, 'set', 'channel', 'beta')
    call(engine, '--json', 'check', '--app', APP, codes=(4,))
    check(json.loads(receipt.read_text())['version']!='0.2.2-alpha.9', 'trust downgrade is rejected before replacement')
    setup = next(args.next.glob('*-win-x64-setup.exe')).resolve()
    call(setup, '--silent', '--dir', work/'new installation', codes=(18,))
    call(old/'_cyinstall/cyinstall.exe', '--json', 'uninstall', '--app', APP)
    check((profile/'migration-sentinel.txt').read_text()=='preserved profile', 'trusted uninstall preserves profile')
    call(setup, '--silent', '--dir', work/'new installation')
    check(json.loads(receipt.read_text())['signing']['mode']=='github', 'explicit new install adopts GitHub mode')
    check((profile/'migration-sentinel.txt').read_text()=='preserved profile', 'fresh installation reuses preserved profile')
    call(engine, '--json', 'verify', '--app', APP)
    call(engine, '--json', 'uninstall', '--app', APP)
    (work/'report.json').write_text(json.dumps({'passed':passed}, indent=2), encoding='utf-8')

if __name__=='__main__':main()
