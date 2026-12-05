"""Create distributable application and plugin archives from tracked sources.
Copyright (C) 2026 Cyberalien. SPDX-License-Identifier: AGPL-3.0-or-later.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from check_publication import content_issues
from CyInstaller.package import build_release

ROOT = Path(__file__).resolve().parents[1]


def git(*args):
    return subprocess.check_output(['git', '-c', 'safe.directory='+ROOT.as_posix(), *args], cwd=ROOT)


def plugin_sources():
    """Only the integrated plugin, including new modules in a local source build."""
    folder=ROOT/'Plugins/CyInsights'
    excluded={'Binaries','Intermediate','Saved','__pycache__'}
    entries={}
    for path in folder.rglob('*'):
        if not path.is_file() or excluded.intersection(path.relative_to(folder).parts):
            continue
        if not path.resolve().is_relative_to(folder.resolve()):
            raise SystemExit('Plugin source escapes its directory')
        entries[path.relative_to(ROOT).as_posix()]=path.read_bytes()
    return entries


def windows_signatures(binaries, require_signed=False):
    """Read Authenticode afresh; never trust a stale hand-written manifest."""
    # Permit this local, reviewed script in this child process only. Keep
    # downloaded scripts subject to signature checks; no machine policy changes.
    host=shutil.which('pwsh.exe') or shutil.which('powershell.exe')
    if not host:
        raise SystemExit('PowerShell is required to verify Windows release signatures')
    command = [host, '-NoProfile', '-ExecutionPolicy', 'RemoteSigned', '-File', str(ROOT/'Tools/SignWindowsRelease.ps1'),
               '-Directory', str(binaries), '-VerifyOnly']
    if require_signed:
        command.append('-RequireSigned')
    environment=os.environ.copy()
    # Prefer the modern host when present. If only Windows PowerShell is
    # available, let it initialize its own built-in module search path.
    if Path(host).name.lower()=='powershell.exe':environment.pop('PSModulePath',None)
    subprocess.run(command, check=True, capture_output=True, env=environment)
    report = json.loads((binaries/'windows-signatures.json').read_text(encoding='utf-8-sig'))
    for record in report['files']:
        path = (binaries/record['path']).resolve()
        if not path.is_relative_to(binaries) or hashlib.sha256(path.read_bytes()).hexdigest() != record['sha256']:
            raise SystemExit('Binary changed after signature verification')
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binaries', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--version', required=True)
    parser.add_argument('--require-signed', action='store_true', help='Reject unsigned, untrusted or untimestamped product binaries')
    parser.add_argument('--cyinstaller',type=Path,required=True,help='SHA-256-pinned official cyinstall.exe, with its matching UI beside it')
    parser.add_argument('--previous',type=Path,help='Previous compatible CyInstaller update.json; enforces identity and increasing version')
    parser.add_argument('--reuse-binaries-from',type=Path,help='Validated previous Windows payload ZIP; verify identical executables and retain their source provenance')
    args = parser.parse_args()
    if not args.version or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-' for c in args.version):
        raise SystemExit('Invalid version label')
    product_version=json.loads((ROOT/'VERSION.json').read_text(encoding='utf-8'))['version']
    if not re.fullmatch(r'v?\d+\.\d+\.\d+(?:-[A-Za-z0-9.-]+)?',args.version) or args.version.removeprefix('v') != product_version:
        raise SystemExit('Release tag does not match VERSION.json; rebuild the matching version before packaging')
    binaries = args.binaries.resolve()
    output = args.output.resolve()
    if output != ROOT/'build' and ROOT/'build' not in output.parents:
        raise SystemExit('Release output must stay within the workspace build directory')
    output.mkdir(parents=True, exist_ok=True)
    tracked = [p for p in git('ls-files', '--cached', '--others', '--exclude-standard', '-z').decode().split('\0') if p and (ROOT/p).is_file()]
    app = {}
    binary_commit=git('rev-parse','HEAD').decode().strip()
    binary_dirty=bool(git('status','--porcelain'))
    if args.reuse_binaries_from:
        with ZipFile(args.reuse_binaries_from) as prior:
            previous_build=json.loads(prior.read('release-manifest.json'))
            if previous_build['version']!=args.version or previous_build['source_dirty'] or not re.fullmatch(r'[a-f0-9]{40}',previous_build['source_commit']):
                raise SystemExit('Reused binaries need a clean, version-matched source provenance')
            for name in ('CyInsightsApp.exe','CyInsightsCli.exe','CyCaptureTool.exe'):
                data=(binaries/name).read_bytes()
                if data!=prior.read(name) or hashlib.sha256(data).hexdigest()!=previous_build['files'][name]:
                    raise SystemExit('Validated executable changed: '+name)
            binary_commit=previous_build['source_commit']
            binary_dirty=False
    signatures = windows_signatures(binaries, args.require_signed)
    for name in ('CyInsightsApp.exe', 'CyInsightsCli.exe', 'CyCaptureTool.exe'):
        data = (binaries/name).read_bytes()
        matching = [r for r in signatures['files'] if r['path'] == name]
        if len(matching) != 1 or hashlib.sha256(data).hexdigest() != matching[0]['sha256']:
            raise SystemExit('Executable changed after signature verification: '+name)
        if name=='CyInsightsApp.exe' and matching[0].get('product_version')!=product_version:
            raise SystemExit('Windows application version does not match VERSION.json; rebuild before packaging')
        if content_issues(name, data):
            raise SystemExit('Executable failed publication inspection: '+name)
        app[name] = data
    app['windows-signatures.json'] = json.dumps(signatures, indent=2).encode()
    # Instrumented builds share the host's runtime; never package a private copy
    # per SDK module. Noninstrumented builds have no additional runtime.
    runtime=binaries/'CyInsightLib.dll'
    if runtime.is_file():
        app['CyInsightLib.dll']=runtime.read_bytes()
    app['LICENCES/CyDoc-MIT.txt']=(ROOT/'LICENCES/CyDoc-MIT.txt').read_bytes()
    app['Docs/AiIntegration.md']=(ROOT/'Docs/AiIntegration.md').read_bytes()
    app['Docs/CyMcp080Validation.md']=(ROOT/'Docs/CyMcp080Validation.md').read_bytes()
    # Ship the complete checked CyDoc tree; no build tools or Node runtime.
    help_root=binaries/'Documentation'
    help_manifest=json.loads((help_root/'DocData/export-sha256.json').read_text(encoding='utf-8'))
    for name,expected in help_manifest['files'].items():
        path=(help_root/name).resolve()
        if not path.is_relative_to(help_root.resolve()) or hashlib.sha256(path.read_bytes()).hexdigest()!=expected:
            raise SystemExit('Offline help export changed: '+name)
        app['Documentation/'+name]=path.read_bytes()
    app['Documentation/DocData/export-sha256.json']=(help_root/'DocData/export-sha256.json').read_bytes()
    for name in tracked:
        # Preserve native AI contracts and licensed dependency notices;
        # do not copy an existing virtualenv or its machine-specific config.
        if name.startswith(('LICENCES/', 'AI/')) or name in ('LICENSE', 'THIRD-PARTY-CyGPUInspector.md'):
            app[name] = (ROOT/name).read_bytes()
        if name.startswith(('Tools/NativeTiming/', 'Tools/NativeTasks/', 'Tools/NativeActivities/')) or name == 'Tools/InstallNativeReaders.ps1':
            app[name] = (ROOT/name).read_bytes()
    app['README.txt'] = (
        'CyInsights '+args.version+' / Windows x64\n'
        'Extract the complete archive and run CyInsightsApp.exe.\n'
        'The Portable ZIP includes cyinsights-portable.txt: settings, readers and logs use Data/.\n'
        'Installed and portable copies update through their own _cyinstall engine. Keep Data/.\n'
        'GitHub mode uses HTTPS and SHA-256 without an Ed25519 publisher signature.\n'
        'CyInstaller Setup installs per user into a new empty folder and creates Start menu shortcuts.\n'
        'Managed installations use Help > Updates and the included CyInstaller engine. Stable is the default.\n'
        'Keep the complete Documentation folder. Open Documentation/Documentation.html for the English/French manual.\n'
        'Register your Unreal engine root folder in Session; no automatic installation scan is performed.\n'
        'On first launch, native readers are built automatically in the background, with\n'
        'progress, log and cancellation. No script needs to be run manually. Results are\n'
        'cached in local application data for subsequent launches.\n'
        'This preparation requires licensed UE 5.5-5.8 and VS C++/CMake tools.\n'
        'UE 5.8 needs MSVC 14.44. Unreal is not rebuilt. The CSV bridge remains available\n'
        'if preparation is cancelled or dependencies are missing. Open a .utrace or .cycapture.\n'
        'CyInsightLib .cytrace files open directly, without Unreal, with timings, counters and structured logs.\n'
        'The native AI Inspector, tools and analysis method are built into the app.\n'
        'For native chat, open AI Inspector > Assistant; external MCP settings are in Connection.\n'
        'CyMCPSDK and CyInsightsCli are included; no Python runtime installation is needed.\n'
        'Native Unreal adapters are supplied as sources, not prebuilt Engine Tools.\n'
        'See Documentation/Documentation.html and the matching release sources for licensing and native readers.\n'
    ).encode()
    app['release-manifest.json'] = json.dumps({
        'version': args.version, 'source_commit': binary_commit,
        'source_dirty': binary_dirty,
        'packaging_commit': git('rev-parse','HEAD').decode().strip(),
        'packaging_dirty': bool(git('status','--porcelain')), 'distribution': 'windows-cyinstaller-payload',
        'signed': signatures['signed'], 'signature_report': 'windows-signatures.json',
        'antivirus_verdict': 'not_established_by_signature_or_build_provenance',
        'native_readers': 'automatic local preparation at launch with licensed Unreal and VS C++ tools',
        'files': {name: hashlib.sha256(data).hexdigest() for name, data in sorted(app.items())},
    }, indent=2).encode()
    portable=dict(app)
    portable['cyinsights-portable.txt']=b'CyInsights portable mode. Keep this file beside the EXE. Application settings and caches use Data/.\n'
    portable_manifest=json.loads(app['release-manifest.json'])
    portable_manifest['distribution']='windows-portable'
    portable_manifest['files']={name:hashlib.sha256(data).hexdigest() for name,data in sorted(portable.items()) if name!='release-manifest.json'}
    portable['release-manifest.json']=json.dumps(portable_manifest,indent=2).encode()
    plugins = plugin_sources()
    for name in help_manifest['files']:
        plugins['Documentation/'+name]=(help_root/name).read_bytes()
    plugins['Documentation/DocData/export-sha256.json']=(help_root/'DocData/export-sha256.json').read_bytes()
    for name in ('Docs/UnrealCompatibility.md', 'Docs/Licensing.md', 'LICENSE'):
        plugins[name] = (ROOT/name).read_bytes()
    plugins['README.txt'] = b'Unreal plugin sources. Copy Plugins/CyInsights into your project Plugins directory and build with your licensed engine. See Docs/UnrealCompatibility.md and Docs/Licensing.md. No compiled Unreal binaries are included.\n'
    sdk={name:data for name,data in app.items() if name.startswith(('AI/','LICENCES/','Documentation/')) or name in ('LICENSE','THIRD-PARTY-CyGPUInspector.md','CyInsightsCli.exe','CyInsightLib.dll')}
    sdk['Docs/AiIntegration.md']=(ROOT/'Docs/AiIntegration.md').read_bytes()
    sdk['Docs/CyMcp080Validation.md']=(ROOT/'Docs/CyMcp080Validation.md').read_bytes()
    sdk['README.txt']=b'Native CyInsightsCli with CyMCPSDK 0.8.0. Embedded Code Mode and the lazy documentation index are enabled by default, with explicit opt-outs. No Python or JavaScript runtime installation. Use --help, list, describe, invoke and mcp. See Docs/AiIntegration.md. Keep the complete Documentation folder and any shared runtime DLL. Model services and credentials are user supplied.\n'
    archives = []
    for label, entries in (('Unreal-Plugins-Source', plugins), ('AI-SDK',sdk)):
        archive = output/('CyInsights-'+args.version+'-'+label+'.zip')
        if archive.exists():
            raise SystemExit('Refusing to replace an existing release archive')
        with ZipFile(archive, 'w', ZIP_DEFLATED, compresslevel=6) as z:
            for name, data in sorted(entries.items()):
                if not name.endswith('.whl') and content_issues(name, data):
                    raise SystemExit('Package entry failed publication inspection: '+name)
                z.writestr(name, data)
        with ZipFile(archive) as z:
            if z.testzip() is not None or set(z.namelist()) != set(entries):
                raise SystemExit('Release archive verification failed')
        archives.append(archive)
    archives.extend(build_release(app,output,product_version,args.cyinstaller,portable,args.previous))
    checksums = output/'SHA256SUMS.txt'
    checksums.write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in archives), encoding='utf-8')
    print(json.dumps({'archives': [dict(name=p.name, bytes=p.stat().st_size) for p in archives]}))


if __name__ == '__main__':
    main()
