"""One specifically authorized stable release. No overwrite / force / deletion.
Run only after the native Windows build, export, package and updater gates pass.
The public release is made visible atomically after all draft assets match.
"""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

REPO = 'mirsh1b/SINGLE-MMORPG'
TAG = 'v0.1.1'
PREVIOUS = 'v0.1.0'
NAMES = ('single-mmorpg-windows-amd64.zip', 'SINGLE-MMORPG-Launcher.exe', 'launcher-manifest-v1.json')


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def gh(*args):
    p = subprocess.run(['gh', *args], check=True, stdout=subprocess.PIPE, text=True, encoding='utf-8')
    return p.stdout


def api(path):
    return json.loads(gh('api', f'repos/{REPO}/{path}'))


def sha(file):
    with file.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def verify_local(folder):
    require({p.name for p in folder.iterdir()} == set(NAMES), 'Unexpected/missing artifact contents')
    files = {name: {'name': name, 'size': (folder/name).stat().st_size, 'digest': 'sha256:' + sha(folder/name)} for name in NAMES}
    manifest = json.loads((folder/NAMES[2]).read_text(encoding='utf-8'))
    require(manifest['schemaVersion'] == 1 and manifest['channel'] == 'stable', 'Manifest not stable schema 1')
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'launcher'))
    from build_manifest import package
    for kind, version, name in [('game', '0.1.1', NAMES[0]), ('launcher', '0.1.3', NAMES[1])]:
        c = manifest[kind]
        require(c['version'] == version and set(c['platforms']) == {'windows-x86_64'}, 'Incorrect component version/platform')
        entry = 'SingleMMORPG.exe' if kind == 'game' else None
        proposed = package(folder/name, TAG, entry)
        require(c['platforms']['windows-x86_64'] == proposed, 'Manifest package or full inventory mismatch')
        print(kind, version, files[name], flush=True)
    return files


def verify_remote(release, files, draft):
    require(release['tag_name'] == TAG and release['draft'] == draft and not release['prerelease'], 'Release state/tag mismatch')
    actual = {a['name']: {k: a[k] for k in ('name', 'size', 'digest')} for a in release['assets']}
    require(actual == files, 'Published release asset inventory/size/hash mismatch')


def main():
    require(os.environ.get('GITHUB_REPOSITORY') == REPO and os.environ.get('GITHUB_REF') == 'refs/heads/main' and os.environ.get('GITHUB_EVENT_NAME') == 'push' and os.environ.get('SINGLE_RELEASE_ONCE') == TAG, 'Release not explicitly enabled')
    commit = os.environ.get('GITHUB_SHA', '')
    require(re.fullmatch('[a-f0-9]{40}', commit), 'Missing exact built commit SHA')
    folder = Path(sys.argv[1]).resolve(strict=True)
    notes = Path(sys.argv[2]).resolve(strict=True)
    files = verify_local(folder)
    previous = api('releases/latest')
    require(previous['tag_name'] == PREVIOUS and not previous['draft'] and not previous['prerelease'], 'Stable release advanced; refusing to replace it')
    require(not any(r['tag_name'] == TAG for r in api('releases?per_page=100')), 'Release tag already exists; no overwrite')
    require(not any(r['ref'] == f'refs/tags/{TAG}' for r in api(f'git/matching-refs/tags/{TAG}')), 'Git tag already exists; no overwrite')
    # Keep latest unchanged until every asset is present with exact SHA-256.
    args = [str(folder/name) for name in NAMES]
    gh('release', 'create', TAG, *args, '--repo', REPO, '--target', commit, '--draft', '--title', 'SINGLE MMORPG v0.1.1 · Windows x64', '--notes-file', str(notes))
    for i in range(10):
        # Drafts are returned by the authenticated release collection/ID,
        # not the public tags endpoint (which can return HTTP 404).
        matches = [r for r in api('releases?per_page=100') if r['tag_name'] == TAG]
        require(len(matches) == 1, 'Expected one staged draft release')
        draft = api(f"releases/{matches[0]['id']}")
        try:
            verify_remote(draft, files, True)
            break
        except RuntimeError:
            if i == 9: raise
            time.sleep(3)
    require(draft['target_commitish'] == commit, 'Draft target differs from verified build')
    require(api('releases/latest')['tag_name'] == PREVIOUS, 'Stable tag advanced while staging; no public change made')
    gh('api', '--method', 'PATCH', f"repos/{REPO}/releases/{draft['id']}", '-F', 'draft=false', '-f', 'make_latest=true')
    for i in range(10):
        release = api('releases/latest')
        if release['tag_name'] == TAG: break
        if i == 9: raise RuntimeError('New public latest tag not observed')
        time.sleep(3)
    verify_remote(release, files, False)
    require(release.get('published_at'), 'Public publication timestamp missing')
    print('Verified public stable release:', release['html_url'], release['published_at'], 'commit', commit, flush=True)


if __name__ == '__main__':
    main()
