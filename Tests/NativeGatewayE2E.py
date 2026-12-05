"""Owned portable application: gateway calls over CLI, HTTP and native MCP stdio."""
import argparse
import json
import shutil
import subprocess
import time
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument('--binaries',type=Path,required=True)
p.add_argument('--output',type=Path,required=True)
p.add_argument('--code-mode',action='store_true')
p.add_argument('--defaults',action='store_true',help='Omit feature options to verify application defaults')
a=p.parse_args();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
app=a.output/'app';app.mkdir(exist_ok=True)
for name in ('CyInsightsApp.exe','CyInsightsCli.exe','CyInsightLib.dll'):
    source=a.binaries/name
    if source.is_file():shutil.copy2(source,app/name)
shutil.copytree(a.binaries/'Documentation',app/'Documentation',dirs_exist_ok=True)
(app/'cyinsights-portable.txt').write_text('Owned gateway validation')
options=app/'Data/AI/Native/0/options.json';options.parent.mkdir(parents=True,exist_ok=True)
settings={'accessProfile':'local_controlled'}
if not a.defaults:settings.update(codeMode=a.code_mode,documentation={'enabled':True})
options.write_text(json.dumps(settings))
exit_file=a.output/'exit.marker';exit_file.unlink(missing_ok=True)
process=subprocess.Popen([str(app/'CyInsightsApp.exe'),'--ai-enable','--test-exit-file',str(exit_file)])
cli=app/'CyInsightsCli.exe'
def call(name,args=None,target=None,ok=True):
    r=subprocess.run([str(cli),'invoke',name,'--json',json.dumps(args or {}),*(target or ['--pid',str(process.pid)])],capture_output=True,timeout=30)
    if ok:assert r.returncode==0,(name,r.stderr.decode(errors='replace'))
    else:assert r.returncode!=0,name
    return json.loads(r.stdout) if r.stdout else None
def mcp(target):
    child=subprocess.Popen([str(cli),'mcp',*target],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    try:
        def rpc(ident,method,params):
            child.stdin.write((json.dumps({'jsonrpc':'2.0','id':ident,'method':method,'params':params})+'\n').encode());child.stdin.flush()
            while True:
                line=child.stdout.readline()
                assert line,child.stderr.read().decode(errors='replace')
                result=json.loads(line)
                if result.get('id')==ident:
                    assert 'error' not in result,result
                    return result['result']
        rpc(1,'initialize',{'protocolVersion':'2025-11-25','capabilities':{},'clientInfo':{'name':'gateway-fixture','version':'1'}})
        tools=rpc(2,'tools/list',{})['tools'];assert len(tools)==(6 if a.code_mode else 5)
        result=rpc(3,'tools/call',{'name':'cy_tools_search','arguments':{'view':'categories'}})
        assert not result.get('isError'),result
        if a.code_mode:
            result=rpc(4,'tools/call',{'name':'cy_tools_execute','arguments':{'code':"return (await tools.call('app.get_state',{})).generation;"}})
            assert not result.get('isError'),result
    finally:
        child.stdin.close()
        try:child.wait(timeout=10)
        except subprocess.TimeoutExpired:child.terminate();child.wait(timeout=10)
try:
    deadline=time.monotonic()+90
    while True:
        try:state=call('get_state');break
        except (AssertionError,subprocess.TimeoutExpired):
            assert process.poll() is None,'Application exited'
            if time.monotonic()>deadline:raise
            time.sleep(.2)
    categories=call('cy_tools_search',{'view':'categories'});assert categories['total_functions']==48
    assert call('cy_tools_search',{'category':'timing','query':'hotspot'})['tools'][0]['name']=='timing.hotspots'
    docs=call('cy_tools_search',{'view':'documentation','kind':'ai'})['documentation'];assert docs[0]['readable']
    assert call('cy_resources_read',{'uri':docs[0]['uri']})['contents']
    grep={'text':'id','limit':1,'context_lines':1}
    page=call('cy_tools_call',{'name':'analysis.get_analysis_guide','arguments':{},'grep':grep})
    assert page['matches'] and not page['complete']
    uri=page['resource']['uri']
    following=call('cy_resources_grep',{**grep,'uri':uri,'cursor':page['nextCursor']});assert following['matches']
    if a.code_mode:
        out=call('cy_tools_execute',{'code':"const s=await tools.call('app.get_state',{});const c=await tools.call('app.get_capabilities',{});return {generation:s.generation,hasCapabilities:!!c};"})
        assert out['calls']==2 and out['result']['generation']==state['generation']
        call('cy_tools_execute',{'code':"return await tools.call('view.filter_function',{function:'denied'});"},ok=False)
    else:call('cy_tools_execute',{'code':'return 1;'},ok=False)
    connection=json.loads((options.parent/f'connection-{process.pid}.json').read_text())
    for target in (['--pid',str(process.pid)],['--url',connection['url']]):mcp(target)
    report={'status':'passed','codeMode':a.code_mode,'operations':48,'routes':['CLI named pipe','HTTP SDK','native MCP stdio PID','native MCP stdio URL'],'grep':'retained paginated result','documentation':'registered lazy AI guide','policies':'controlled mutation denied'}
    (a.output/'result.json').write_text(json.dumps(report,indent=2));print(json.dumps(report))
finally:
    exit_file.write_text('exit')
    try:process.wait(timeout=20)
    except subprocess.TimeoutExpired:process.terminate();process.wait(timeout=10)
