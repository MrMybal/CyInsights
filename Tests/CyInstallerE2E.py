"""Real GitHub-mode CyInstaller installation/update QA in an isolated sandbox.

Run prepare, apply and verify with two locally generated releases. The real app
renders a reopened session and confirms startup. No GitHub request or machine
installation occurs. Interactive window choices require separate UI validation.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import time
import winreg

ROOT=Path(__file__).resolve().parents[1]
APP='mrmybal.cyinsights'

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--phase',choices=['prepare','apply','verify'],required=True)
    p.add_argument('--work',type=Path,required=True)
    p.add_argument('--initial',type=Path)
    p.add_argument('--next',type=Path)
    p.add_argument('--engine',type=Path)
    p.add_argument('--adapter',type=Path)
    a=p.parse_args()
    work=a.work.resolve()
    if not work.is_relative_to(ROOT/'build'):raise SystemExit('QA output must stay in the workspace build directory')
    report=[]
    def check(value,label):
        if not value:raise AssertionError(label)
        report.append(label);print('PASS '+label,flush=True)
    if a.phase=='prepare':
        if work.exists():raise SystemExit('Use a fresh QA directory; no existing test data is deleted')
        work.mkdir(parents=True)
        initial=a.initial.resolve();next_release=a.next.resolve();engine=a.engine.resolve()
        old=json.loads((initial/'update.json').read_text(encoding='utf-8'))
        new=json.loads((next_release/'update.json').read_text(encoding='utf-8'))
        config={'work':str(work),'sandbox':str(work/'sandbox'),'releases':str(work/'releases'),
                'engine':str(engine),'old':old['version'],'new':new['version']}
        for source,data in [(initial,old),(next_release,new)]:
            destination=Path(config['releases'])/'MrMybal/CyInsights'/('v'+data['version'])
            destination.mkdir(parents=True)
            for file in source.iterdir():
                if file.is_file():shutil.copyfile(file,destination/file.name)
        (work/'context.json').write_text(json.dumps(config,indent=2),encoding='utf-8')
    else:config=json.loads((work/'context.json').read_text(encoding='utf-8'))
    sandbox=Path(config['sandbox']);releases=Path(config['releases']);engine=Path(config['engine'])
    target=sandbox/'LocalAppData/Programs/CyInsights-CyInstaller'
    profile=sandbox/'LocalAppData/CyInsights'
    env=os.environ.copy();env.update(CYI_SANDBOX=str(sandbox),CYI_RELEASES_DIR=str(releases),LOCALAPPDATA=str(sandbox/'LocalAppData'))
    def call(exe,*args,codes=(0,)):
        done=subprocess.run([str(exe),*map(str,args)],env=env,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=600)
        events=[]
        for line in done.stdout.splitlines():
            try:events.append(json.loads(line))
            except ValueError:pass
        result=next((e for e in reversed(events) if e.get('type')=='result'),{})
        with (work/'engine-events.jsonl').open('a',encoding='utf-8') as f:
            f.write(json.dumps({'arguments':list(map(str,args)),'exit':done.returncode,'stdout':done.stdout,'stderr':done.stderr})+'\n')
        if done.returncode not in codes:raise AssertionError(f'Engine exit {done.returncode}: {args}\n{done.stdout}\n{done.stderr}')
        return result
    def run(*args,codes=(0,)):return call(engine,'--json',*args,codes=codes)
    def receipt():return json.loads((sandbox/f'LocalAppData/CyInstaller/apps/{APP}/receipt.json').read_text(encoding='utf-8'))
    if a.phase=='prepare':
        old_folder=releases/'MrMybal/CyInsights'/('v'+config['old'])
        new_folder=releases/'MrMybal/CyInsights'/('v'+config['new'])
        old=json.loads((old_folder/'update.json').read_text(encoding='utf-8'))
        new=json.loads((new_folder/'update.json').read_text(encoding='utf-8'))
        legacy=sandbox/'LocalAppData/Programs/CyInsights';legacy.mkdir(parents=True)
        (legacy/'keep.txt').write_text('Old installation is not removed',encoding='utf-8')
        profile.mkdir(parents=True);(profile/'appearance.txt').write_text('dark\ncomfortable\nfr\n',encoding='utf-8')
        (profile/'updates.json').write_text('{"automatic":false}',encoding='utf-8')
        (profile/'AI').mkdir();(profile/'AI/history-sentinel.txt').write_text('retained',encoding='utf-8')
        registry=r'Software\CyInstaller-Sandbox\HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\CyInsights'
        with winreg.CreateKey(winreg.HKEY_CURRENT_USER,registry) as key:
            winreg.SetValueEx(key,'InstallLocation',0,winreg.REG_SZ,str(legacy))
            winreg.SetValueEx(key,'UninstallString',0,winreg.REG_SZ,'DO_NOT_RUN_OLD_UNINSTALLER')
        occupied=work/'occupied';occupied.mkdir();sentinel=occupied/'keep.txt';sentinel.write_text('must survive',encoding='utf-8')
        setup=old_folder/old['assets']['win-x64']['setup']['file']
        # Execute the actual offline Setup (the engine handles embedded extraction).
        call(setup,'--silent','--dir',occupied,codes=(2,3,18))
        check(sentinel.read_text(encoding='utf-8')=='must survive','nonempty first-install destination refused without data loss')
        call(setup,'--silent','--dir',target)
        check(receipt()['version']==config['old'],'offline Setup creates real initial receipt')
        check((target/'_cyinstall/cyinstall-ui.exe').is_file(),'matching CLI and native UI installed by engine')
        run('verify','--app',APP)
        check((profile/'AI/history-sentinel.txt').read_text()=='retained' and (legacy/'keep.txt').is_file(),'legacy files/profile remain untouched')
        if a.adapter:
            call(a.adapter.resolve(),target,'info')
            check(True,'real C++ process adapter reads real engine receipt')
        call(target/'CyInsightsApp.exe','--no-update-check','--snapshot',work/'initial-app.png','--ui-size','1200x800')
        check(run('config','--app',APP,'get','auto_check')['value'] is False,'real application migrates explicit legacy automatic-check choice')
        # No stable release exists in this private test fixture; never offer an alpha in Stable.
        stable=run('check','--app',APP,codes=(0,5))
        check(stable.get('code') not in (100,102),'default Stable never offers prerelease fixture')
        run('config','--app',APP,'set','channel','beta')
        check(run('check','--app',APP,codes=(100,))['latest_version']==config['new'],'Beta discovers strictly newer GitHub-mode release')
        payload=new_folder/new['assets']['win-x64']['payload']['file'];original=payload.read_bytes()
        try:
            payload.write_bytes(original+b'corrupt')
            run('update','--app',APP,'--download-only',codes=(4,))
            check(receipt()['version']==config['old'],'invalid payload size/hash rejected before replacement')
        finally:payload.write_bytes(original)
        signature=new_folder/'cyinstaller.json';original=signature.read_bytes()
        try:
            signature.write_bytes(b'!'*len(original))
            run('update','--app',APP,'--download-only',codes=(4,))
            check(receipt()['version']==config['old'],'tampered manifest hash rejected without replacing app')
        finally:signature.write_bytes(original)
        run('check','--app',APP,codes=(100,102))
        run('update','--app',APP,'--download-only',codes=(102,))
        check(True,'full GitHub-mode release downloaded and verified (102)')
        offline=releases.with_name(releases.name+'-offline');releases.rename(offline)
        try:
            cached=run('check','--app',APP,codes=(0,100,102))
            check(cached.get('offline') is True,'offline check explicitly reports cached metadata')
        finally:offline.rename(releases)
        # Public documentation reader and both Unicode capture paths are actual app inputs.
        traces=[]
        for name in ['trace one.csv','trace deux é.csv']:
            file=work/name;file.write_text('ThreadId,ThreadName,TimerId,TimerName,StartTime,EndTime,Depth\n10,GameThread,1,Frame,0,0.030,0\n10,GameThread,2,Work,0.001,0.005,1\n',encoding='utf-8');traces.append(str(file))
        (work/'input-session.json').write_text(json.dumps({'app_id':APP,'paths':traces}),encoding='utf-8')
        config.update(target=str(target),profile=str(profile),traces=traces)
        (work/'context.json').write_text(json.dumps(config,indent=2),encoding='utf-8')
    elif a.phase=='apply':
        screenshot=work/'updated-app.png'
        arguments=subprocess.list2cmdline(['--no-update-check','--cy-session',str(work/'input-session.json'),
                                          '--snapshot',str(screenshot),'--ui-size','1200x800'])
        if receipt()['version']!=config['new']:
            busy=subprocess.Popen([str(target/'CyInsightsCli.exe'),'mcp'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,env=env)
            try:
                time.sleep(.5)
                check(busy.poll() is None,'real CLI process remains active for process-lock test')
                run('update','--app',APP,'--apply',codes=(7,))
                check(receipt()['version']==config['old'],'running CLI prevents update without a force kill')
            finally:
                busy.terminate();busy.communicate(timeout=10)
            run('update','--app',APP,'--apply','--relaunch','--relaunch-args',arguments)
        deadline=time.monotonic()+240
        document_report=screenshot.with_name(screenshot.name+'.documents.json')
        while time.monotonic()<deadline:
            logs=list((profile/'Logs').glob('CyInsightsApp-*.log'))
            restarted=[p.read_text(encoding='utf-8') for p in logs if 'Updated from '+config['old'] in p.read_text(encoding='utf-8')]
            if document_report.exists() and not (sandbox/f'LocalAppData/CyInstaller/apps/{APP}/startup.json').exists() and any('Closed' in text for text in restarted):break
            time.sleep(.1)
        check(document_report.exists(),'engine relaunches the real app and it renders the updated session')
        document=json.loads(document_report.read_text(encoding='utf-8'))
        check(sorted(Path(d['path']).as_posix() for d in document['documents'])==sorted(Path(p).as_posix() for p in config['traces']),
              'real app reopens both captured Unicode trace paths after update')
    else:
        check(receipt()['version']==config['new'],'accepted update replaced real installation with new version')
        run('verify','--app',APP)
        logs=sorted((profile/'Logs').glob('CyInsightsApp-*.log'),key=lambda p:p.stat().st_mtime)
        texts=[p.read_text(encoding='utf-8') for p in logs]
        check(any('Updated from '+config['old'] in t and 'Update session restored' in t for t in texts),'real application consumes updated-from and reopens update session')
        startup=sandbox/f'LocalAppData/CyInstaller/apps/{APP}/startup.json'
        check(not startup.exists(),'successful real application initialization confirms startup')
        run('rollback','--app',APP)
        check(receipt()['version']==config['old'],'engine rollback restores previous application')
        run('update','--app',APP,'--apply')
        for _ in range(3):run('startup','--app',APP)
        check(run('startup','--app',APP,codes=(103,))['code']==103,'unconfirmed update suggests rollback (103)')
        run('confirm','--app',APP)
        run('uninstall','--app',APP)
        check((profile/'AI/history-sentinel.txt').read_text()=='retained','normal uninstall preserves user data')
        check((sandbox/'LocalAppData/Programs/CyInsights/keep.txt').is_file(),'normal uninstall leaves old installation untouched')
        call(engine,'--json','install','--manifest',releases/'MrMybal/CyInsights'/('v'+config['new'])/'cyinstaller.json',
             '--payload',releases/'MrMybal/CyInsights'/('v'+config['new'])/f'CyInsights-{config["new"]}-win-x64.zip',
             '--version',config['new'],'--dir',target)
        check((profile/'AI/history-sentinel.txt').read_text()=='retained','retry/reinstall preserves profile without repeating legacy removal')
        run('uninstall','--app',APP)
    (work/(a.phase+'-report.json')).write_text(json.dumps({'passed':report},indent=2),encoding='utf-8')

if __name__=='__main__':main()
