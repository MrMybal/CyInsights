"""Validate corrected packaging with real, already-built application binaries.

The lower-version update fixture changes only installer metadata; it does not
represent a newly compiled application. No real user installation is touched.
"""
import argparse, hashlib, json, os, shutil, subprocess, time, winreg
from pathlib import Path
from zipfile import ZipFile

ROOT=Path(__file__).resolve().parents[1]
APP='mrmybal.cyinsights'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ['original','corrected','engine','work']:
        parser.add_argument('--'+name,type=Path,required=True)
    args=parser.parse_args(); work=args.work.resolve()
    if not work.is_relative_to(ROOT/'build') or work.exists():raise SystemExit('Choose a fresh work directory in build/')
    work.mkdir(parents=True); report=[]
    def check(ok,text):
        if not ok:raise AssertionError(text)
        report.append(text);print('PASS '+text,flush=True)
    def call(exe,*params,codes=(0,)):
        result=subprocess.run([str(exe),*map(str,params)],env=env,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=600)
        with (work/'events.jsonl').open('a',encoding='utf-8') as f:f.write(json.dumps({'args':list(map(str,params)),'code':result.returncode,'stdout':result.stdout,'stderr':result.stderr})+'\n')
        if result.returncode not in codes:raise AssertionError(f'{params}: {result.returncode}\n{result.stdout}\n{result.stderr}')
        events=[]
        for line in result.stdout.splitlines():
            try:events.append(json.loads(line))
            except ValueError:pass
        return next((e for e in reversed(events) if e.get('type')=='result'),{})
    engine=args.engine.resolve(); new=args.corrected.resolve(); original=args.original.resolve()
    setup=next(new.glob('*-win-x64-setup.exe')); old_setup=next(original.glob('*-win-x64-setup.exe'))
    def run(*params,codes=(0,)):return call(engine,'--json',*params,codes=codes)
    def context(name):
        case=work/name;case.mkdir();sandbox=case/'sandbox'
        return case,sandbox,{**os.environ,'CYI_SANDBOX':str(sandbox),'LOCALAPPDATA':str(sandbox/'LocalAppData'),'CYI_RELEASES_DIR':str(work/'releases')}
    def receipt():return json.loads((sandbox/f'LocalAppData/CyInstaller/apps/{APP}/receipt.json').read_text(encoding='utf-8'))
    def profile_sentinel():
        profile=sandbox/'LocalAppData/CyInsights';profile.mkdir(parents=True,exist_ok=True)
        sentinel=profile/'personal-settings.txt';sentinel.write_text('preserved preferences é',encoding='utf-8');return sentinel
    def launch(target,name):
        call(target/'CyInsightsApp.exe','--no-update-check','--snapshot',case/(name+'.png'),'--ui-size','1200x800')
        check((case/(name+'.png')).is_file(),'real app starts: '+name)
    def uninstall(target,sentinel):
        call(target/'_cyinstall/cyinstall.exe','--json','uninstall')
        check(not (target/'CyInsightsApp.exe').exists() and sentinel.read_text(encoding='utf-8')=='preserved preferences é','uninstall removes program and keeps preferences')

    for custom in [False,True]:
        case,sandbox,env=context('custom' if custom else 'default');sentinel=profile_sentinel()
        target=case/'chosen location é/CyInsights' if custom else sandbox/'LocalAppData/Programs/CyInsights'
        if not custom:
            target.mkdir(parents=True);occupied=target/'legacy-user-file.txt';occupied.write_text('keep')
            call(setup,'--silent',codes=(2,3,18))
            check(occupied.read_text(encoding='utf-8')=='keep' and not (target/'CyInsightsApp.exe').exists(),'occupied canonical destination refused before changing files')
            # Only remove the synthetic file created by this test, never an installation.
            occupied.unlink()
        call(setup,'--silent',*(['--dir',target] if custom else []))
        check(Path(receipt()['install_dir'])==target,'default/custom destination selected by real Setup')
        check(receipt()['signing']=={'mode':'github'} and receipt()['app_id']==APP,'identity and trust unchanged')
        check((sandbox/'StartMenu/CyInsights.lnk').is_file() and not (sandbox/'StartMenu/CyInsights (CyInstaller).lnk').exists(),'shortcut uses the real product name')
        key_path=chr(92).join(['Software','CyInstaller-Sandbox','HKCU','Software','Microsoft','Windows','CurrentVersion','Uninstall',APP])
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER,key_path) as key:check(winreg.QueryValueEx(key,'DisplayName')[0]=='CyInsights','uninstall display name remains CyInsights')
        run('verify','--app',APP);launch(target,'custom' if custom else 'default');uninstall(target,sentinel)

    case,sandbox,env=context('existing-suffixed');sentinel=profile_sentinel();call(old_setup,'--silent')
    old_target=Path(receipt()['install_dir']);check(old_target.name=='CyInsights-CyInstaller','original published Setup reproduces the incorrect folder')
    run('config','--app',APP,'set','channel','beta');run('config','--app',APP,'set','auto_check','false')
    # A same-version setup must not be used as a relocation shortcut.
    call(setup,'--silent',codes=(0,18))
    check(Path(receipt()['install_dir'])==old_target and sentinel.is_file(),'corrected defaults do not move an existing installation')
    saved_channel=run('config','--app',APP,'get','channel')['value'];saved_auto=run('config','--app',APP,'get','auto_check')['value']
    uninstall(old_target,sentinel);call(setup,'--silent');target=Path(receipt()['install_dir'])
    check(target==sandbox/'LocalAppData/Programs/CyInsights','supported uninstall/reinstall selects canonical folder')
    run('config','--app',APP,'set','channel',saved_channel);run('config','--app',APP,'set','auto_check',str(saved_auto).lower())
    check(run('config','--app',APP,'get','channel')['value']=='beta' and run('config','--app',APP,'get','auto_check')['value'] is False,'recorded updater preferences restored through supported commands')
    launch(target,'relocated');uninstall(target,sentinel)

    fixture=work/'update-fixture';payload=work/'fixture-payload';payload.mkdir()
    with ZipFile(next(original.glob('CyInsights-*-win-x64.zip'))) as z:z.extractall(payload)
    # A published manifest references assets embedded in Setup. Supply those
    # unchanged source assets when building this local lower-version fixture.
    fixture_manifest=work/'fixture-manifest';fixture_manifest.mkdir()
    shutil.copytree(ROOT/'.cyinstaller/assets',fixture_manifest/'assets')
    shutil.copyfile(original/'cyinstaller.json',fixture_manifest/'cyinstaller.json')
    call(engine,'--json','release','--manifest',fixture_manifest/'cyinstaller.json','--changelog',ROOT/'CHANGELOG.md','--app-dir',payload,'--version','0.2.2-alpha.8','--out',fixture,'--no-websetup')
    for folder in [fixture,new]:
        version=json.loads((folder/'update.json').read_text(encoding='utf-8'))['version'];dest=work/'releases/MrMybal/CyInsights'/('v'+version);dest.mkdir(parents=True)
        for source in folder.iterdir():
            if source.is_file():shutil.copyfile(source,dest/source.name)
    case,sandbox,env=context('update');sentinel=profile_sentinel();target=case/'custom installed location'
    call(next(fixture.glob('*-setup.exe')),'--silent','--dir',target)
    run('config','--app',APP,'set','channel','beta');run('check','--app',APP,codes=(100,))
    run('update','--app',APP,'--download-only',codes=(102,));run('update','--app',APP,'--apply')
    check(receipt()['version']=='0.2.2-alpha.9' and Path(receipt()['install_dir'])==target,'real update preserves custom destination and advances receipt')
    check((sandbox/'StartMenu/CyInsights.lnk').is_file() and not (sandbox/'StartMenu/CyInsights (CyInstaller).lnk').exists(),'update replaces old shortcut without installer suffix')
    launch(target,'updated');run('verify','--app',APP)
    check(not (sandbox/f'LocalAppData/CyInstaller/apps/{APP}/startup.json').exists(),'updated real app confirms healthy startup')
    uninstall(target,sentinel)
    (work/'report.json').write_text(json.dumps({'passed':report},indent=2),encoding='utf-8')

if __name__=='__main__':main()
