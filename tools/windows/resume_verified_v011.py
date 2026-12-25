"""Finish ONLY the already staged v0.1.1 release, never create or overwrite.
The original native_game job succeeded and exact draft asset hashes match its
retained artifacts. The initial publish script failed GET /releases/tags for
an unpublished draft; address the same immutable draft by numeric ID.
"""
import json
import os
from pathlib import Path
import sys
import time

from publish_verified import api, gh, require, verify_local, verify_remote, REPO, TAG, PREVIOUS

DRAFT_ID = 497714115
BUILT_SHA = '9e35968c9776f0af7d66afd2583c48ee354ba781'
EXPECTED = {
    'single-mmorpg-windows-amd64.zip': (41229045, 'sha256:a335844c7dadaf0188f9c742bd1066e5946a0397654ac78ce3fd1f1d88f9fdb1'),
    'SINGLE-MMORPG-Launcher.exe': (11140608, 'sha256:2725bcac87829159bd59429c25fade864ac3d2093ca8d007bf00c49b021f2c00'),
    'launcher-manifest-v1.json': (1124, 'sha256:5f1ffdaeea9c63a3f92d270d0f6971ae5a8b8c0fc6b0eced8d6e650e7de76150'),
}


def main():
    require(os.environ.get('GITHUB_REPOSITORY')==REPO and os.environ.get('GITHUB_REF')=='refs/heads/main' and os.environ.get('GITHUB_EVENT_NAME')=='push' and os.environ.get('SINGLE_RESUME_DRAFT')==str(DRAFT_ID),'Recovery not explicitly enabled')
    run = api('actions/runs/51845720906')
    require(run['head_sha']==BUILT_SHA,'Run source mismatch')
    jobs = api('actions/runs/51845720906/jobs')['jobs']
    require(any(j['name']=='native_game' and j['conclusion']=='success' for j in jobs),'Native gates did not pass')
    files=verify_local(Path(sys.argv[1]).resolve(strict=True))
    require({k:(v['size'],v['digest']) for k,v in files.items()}==EXPECTED,'Artifact differs from exact native-gated inventory')
    draft=api(f'releases/{DRAFT_ID}')
    require(draft['id']==DRAFT_ID and draft['target_commitish']==BUILT_SHA and not draft.get('published_at'), 'Draft identity or target mismatch')
    verify_remote(draft,files,True)
    require(api('releases/latest')['tag_name']==PREVIOUS,'Stable tag advanced; stop without publication')
    # Single metadata update makes the already complete draft public atomically.
    result=json.loads(gh('api','--method','PATCH',f'repos/{REPO}/releases/{DRAFT_ID}','-F','draft=false','-f','make_latest=true'))
    verify_remote(result,files,False)
    require(result['id']==DRAFT_ID and result.get('published_at'), 'Publication result identity/timestamp mismatch')
    for i in range(10):
        current=api('releases/latest')
        if current['id']==DRAFT_ID: break
        if i==9: raise RuntimeError('Public latest endpoint did not expose exact release')
        time.sleep(3)
    verify_remote(current,files,False)
    print('PUBLIC STABLE',current['html_url'],current['published_at'],'native tested commit',BUILT_SHA,flush=True)


if __name__=='__main__':main()
