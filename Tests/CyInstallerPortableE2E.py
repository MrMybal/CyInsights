"""Real portable relocation/update/rollback checks; all fixtures stay in build/."""
import argparse,hashlib,json,os,shutil,subprocess,time
from pathlib import Path
from zipfile import ZipFile
ROOT=Path(__file__).resolve().parents[1]
APP='mrmybal.cyinsights'
def main():
    p=argparse.ArgumentParser()
    for name in ['initial','next','work','adapter']:p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args();work=a.work.resolve()
    if not work.is_relative_to(ROOT/'build') or work.exists():raise SystemExit('Choose a fresh fixture directory in build/')
    work.mkdir(parents=True);old=json.loads((a.initial/'update.json').read_text());new=json.loads((a.next/'update.json').read_text())
    env={**os.environ,'CYI_SANDBOX':str(work/'sandbox'),'CYI_RELEASES_DIR':str(work/'releases'),'LOCALAPPDATA':str(work/'sandbox/LocalAppData')}
    for folder,data in [(a.initial,old),(a.next,new)]:
        dest=Path(env['CYI_RELEASES_DIR'])/'MrMybal/CyInsights'/('v'+data['version']);dest.mkdir(parents=True)
        for file in folder.iterdir():
            if file.is_file():shutil.copyfile(file,dest/file.name)
    checks=[]
    def check(ok,text):
        if not ok:raise AssertionError(text)
        checks.append(text);print('PASS '+text,flush=True)
    def call(exe,*args,codes=(0,)):
        done=subprocess.run([str(exe),*map(str,args)],env=env,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=600)
        with (work/'events.jsonl').open('a',encoding='utf-8') as f:f.write(json.dumps({'args':list(map(str,args)),'exit':done.returncode,'stdout':done.stdout,'stderr':done.stderr})+'\n')
        if done.returncode not in codes:raise AssertionError(f'Unexpected exit {done.returncode}: {args}\n{done.stdout}\n{done.stderr}')
        events=[]
        for line in done.stdout.splitlines():
            try:events.append(json.loads(line))
            except ValueError:pass
        return next((e for e in reversed(events) if e.get('type')=='result'),{})
    archive=next(a.initial.glob('*-win-x64-portable.zip'))
    copies=[work/'copy A',work/'copy B']
    for folder in copies:
        with ZipFile(archive) as z:z.extractall(folder)
        (folder/'Data').mkdir(exist_ok=True);(folder/'Data/personal.txt').write_text(folder.name)
    moved=work/'moved portable é';copies[0].rename(moved)
    def run(folder,*args,codes=(0,)):return call(folder/'_cyinstall/cyinstall.exe','--json',*args,codes=codes)
    def receipt(folder):return json.loads((folder/'_cyinstall/state/receipt.json').read_text())
    digest=lambda f:hashlib.sha256(f.read_bytes()).hexdigest()
    other_hash=digest(copies[1]/'CyInsightsApp.exe')
    installed=work/'installed copy';call(next(a.next.glob('*-win-x64-setup.exe')),'--silent','--dir',installed)
    installed_hash=digest(installed/'CyInsightsApp.exe')
    profile=Path(env['LOCALAPPDATA'])/'CyInsights';profile.mkdir(parents=True,exist_ok=True);(profile/'untouched.txt').write_text('installed')
    check(run(moved,'verify')['code']==0,'moved portable verifies through its own engine')
    check(call(a.adapter.resolve(),moved,'info')['code']==0,'real C++ adapter accepts engine-created relative portable receipt')
    run(moved,'config','set','channel','beta')
    check(run(moved,'check',codes=(100,))['latest_version']==new['version'],'moved copy discovers newer release')
    local_new=Path(env['CYI_RELEASES_DIR'])/'MrMybal/CyInsights'/('v'+new['version'])
    payload=local_new/new['assets']['win-x64']['portable_payload']['file'];original=payload.read_bytes()
    try:
        payload.write_bytes(original+b'tampered');run(moved,'update','--download-only',codes=(4,))
        check(receipt(moved)['version']==old['version'],'tampered portable payload rejected before replacement')
    finally:payload.write_bytes(original)
    run(moved,'update','--download-only',codes=(102,))
    trace=work/'trace é.csv';trace.write_text('ThreadId,ThreadName,TimerId,TimerName,StartTime,EndTime,Depth\n10,GameThread,1,Frame,0,0.03,0\n',encoding='utf-8')
    session=work/'session.json';session.write_text(json.dumps({'app_id':APP,'paths':[str(trace)]}),encoding='utf-8')
    snapshot=work/'relaunched.png';document=Path(str(snapshot)+'.documents.json')
    arguments=subprocess.list2cmdline(['--no-update-check','--cy-session',str(session),'--snapshot',str(snapshot),'--ui-size','1200x800'])
    run(moved,'update','--apply','--relaunch','--relaunch-args',arguments)
    deadline=time.monotonic()+240
    while time.monotonic()<deadline and not document.is_file():time.sleep(.2)
    check(document.is_file(),'portable update relaunches the real application and renders a session')
    check(any(Path(d['path'])==trace for d in json.loads(document.read_text(encoding='utf-8'))['documents']),'portable relaunch restores the Unicode recording path')
    deadline=time.monotonic()+120
    while time.monotonic()<deadline:
        logs=list((moved/'Data/Logs').glob('CyInsightsApp-*.log'))
        if not (moved/'_cyinstall/state/startup.json').exists() and any('Updated from '+old['version'] in f.read_text(encoding='utf-8') and 'Closed' in f.read_text(encoding='utf-8') for f in logs):break
        time.sleep(.2)
    check(receipt(moved)['version']==new['version'],'portable receipt advances to the new version')
    check((moved/'Data/personal.txt').read_text()=='copy A','portable update preserves personal Data')
    check(not (moved/'_cyinstall/state/startup.json').exists(),'real portable app confirms healthy startup')
    call(moved/'CyInsightsApp.exe','--no-update-check','--updates-view','--snapshot',work/'updates-view.png','--ui-size','1200x800')
    moved_again=work/'moved again';moved.rename(moved_again);run(moved_again,'rollback')
    check(receipt(moved_again)['version']==old['version'],'rollback succeeds after a second move')
    check((moved_again/'Data/personal.txt').read_text()=='copy A','rollback preserves Data')
    check(digest(copies[1]/'CyInsightsApp.exe')==other_hash and (copies[1]/'Data/personal.txt').read_text()=='copy B','other portable copy remains unchanged')
    check(digest(installed/'CyInsightsApp.exe')==installed_hash and (profile/'untouched.txt').read_text()=='installed','separate installed app and profile remain unchanged')
    (work/'report.json').write_text(json.dumps({'passed':checks},indent=2),encoding='utf-8')
if __name__=='__main__':main()
