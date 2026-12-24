"""Refresh the pinned, unmodified CyUI source snapshot from an upstream checkout.

Reads reviewed Git objects only: no network access and no change to the source
checkout. CMakeLists.txt files select which vendored modules are compiled.

To upgrade: review the upstream changes, set REVISION, run this tool, then
build and run the tests. Revision mentions in the documentation are listed at
the end of the run so none of them stays behind.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

REVISION = '5a6254d8a162e560662e85d24043883ef0c1f895'
UPSTREAM = 'https://github.com/MrMybal/CyUI'
TREES = ('include/', 'src/', 'third_party/')
FILES = ('CMakeLists.txt', 'LICENSE', 'README.md', 'README.fr.md', 'THIRD_PARTY_NOTICES.md',
         'VERSION.md', 'VERSION.fr.md', 'docs/AI_GUIDE.md', 'docs/FILTERING.md',
         'docs/LOCALIZATION.md', 'docs/MODULES.md')
ROOT = Path(__file__).resolve().parents[1]
DOCUMENTS = ('README.md', 'README.fr.md', 'LICENCES/SOURCES.txt', 'Docs/Licensing.md',
             'Docs/CyUIMigration.md', 'Docs/AiIntegration.md', 'THIRD-PARTY-CyGPUInspector.md',
             'DEPENDENCIES.lock.json')


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--source', type=Path, required=True, help='CyUI Git checkout')
    args = parser.parse_args()
    source = args.source.resolve()

    def git(*command):
        return subprocess.check_output(['git', '-c', 'safe.directory=' + source.as_posix(),
                                        '-C', str(source), *command])

    tree = git('ls-tree', '-r', '--name-only', '-z', REVISION).decode('utf-8').split('\0')
    selected = sorted(path for path in tree if path in FILES or path.startswith(TREES))
    missing = set(FILES) - set(selected)
    if missing:
        raise SystemExit('Missing upstream files: ' + ', '.join(sorted(missing)))
    # Read everything before touching the snapshot, so a failure leaves it intact.
    contents = {path: git('show', REVISION + ':' + path) for path in selected}
    version = re.search(rb'project\(CyUI VERSION ([0-9.]+)', contents['CMakeLists.txt'])
    if not version:
        raise SystemExit('Cannot read the CyUI version from CMakeLists.txt')

    destination = (ROOT / 'ThirdParty/CyUI').resolve()
    manifest = destination / 'source-sha256.json'
    previous = json.loads(manifest.read_text(encoding='utf-8')) if manifest.exists() else {}
    targets = {path: (destination / path).resolve() for path in previous.keys() | contents.keys()}
    if not all(target.is_relative_to(destination) for target in targets.values()):
        raise SystemExit('Invalid snapshot path')
    # Delete only files owned by the preceding snapshot manifest.
    removed = sorted(previous.keys() - contents.keys())
    for path in removed:
        targets[path].unlink(missing_ok=True)
    for path, data in contents.items():
        targets[path].parent.mkdir(parents=True, exist_ok=True)
        targets[path].write_bytes(data)

    def write_json(path, value):
        path.write_bytes((json.dumps(value, indent=2) + '\n').encode('utf-8'))

    write_json(manifest, {path: hashlib.sha256(data).hexdigest() for path, data in contents.items()})
    write_json(destination / 'snapshot.json', {
        'source': UPSTREAM, 'commit': REVISION, 'version': version[1].decode(),
        'scope': 'Unmodified native snapshot shared by the application and CyMCPSDK ChatUI'})
    print(f'CyUI {version[1].decode()} {REVISION}: {len(contents)} files, {len(removed)} removed')
    for name in DOCUMENTS:
        if REVISION not in (ROOT / name).read_text(encoding='utf-8'):
            print('Update the CyUI version and revision in ' + name)


if __name__ == '__main__':
    main()
