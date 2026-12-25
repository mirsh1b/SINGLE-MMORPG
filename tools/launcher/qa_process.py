"""Run the genuine native launcher, exercise its local HTTP API, and optionally
capture the actual embedded UI in Chromium. Uses only an isolated QA setup,
never a user's installation or save directory. No fake browser HTML/DOM.
"""
import argparse
import hashlib
import json
import os
import struct
import sys
from pathlib import Path
import subprocess
import tempfile
import threading
import time
import urllib.request


def wait_state(url, condition, timeout=30):
    until = time.monotonic() + timeout
    while time.monotonic() < until:
        try:
            with urllib.request.urlopen(url + 'api/state', timeout=2) as response:
                state = json.load(response)
            if condition(state):
                return state
        except OSError:
            pass
        time.sleep(.15)
    raise RuntimeError('launcher state did not settle')


def post(url, action):
    origin = url.split('/', 3)[0] + '//' + url.split('/', 3)[2]
    req = urllib.request.Request(url + 'api/' + action, data=b'{}', headers={'Origin': origin, 'Content-Type': 'application/json'})
    with urllib.request.urlopen(req, timeout=5) as response:
        assert json.load(response)['ok']


def start(binary, data):
    proc = subprocess.Popen([str(binary), '--no-browser', '--data', str(data)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    line = []
    reader = threading.Thread(target=lambda: line.append(proc.stdout.readline()), daemon=True)
    reader.start(); reader.join(12)
    if not line or not line[0].startswith('http://127.0.0.1:'):
        proc.terminate(); proc.wait(timeout=5)
        raise RuntimeError('actual launcher did not expose a loopback address: ' + proc.stderr.read())
    return proc, line[0].strip()


def close(proc, url):
    post(url, 'quit')
    if proc.wait(timeout=12) != 0:
        raise RuntimeError('launcher did not exit cleanly')


def verify_process(binary, root):
    data = root / 'fixture installation'
    data.mkdir()
    # Genuine local QA fixture, not a released game or user save. The game
    # sleeps then writes a marker after the launcher itself has terminated.
    game = b'#!/bin/sh\nsleep 2\nprintf child-survived > "$3/child-alive"\n'
    digest = hashlib.sha256(game).hexdigest()
    dirname = '0.0.1-' + digest[:16]
    entry = data / 'games' / dirname / 'game'
    entry.parent.mkdir(parents=True); entry.write_bytes(game); entry.chmod(0o700)
    (data / 'installed-game.json').write_text(json.dumps({'version':'0.0.1','directory':dirname,'entrypoint':'game','files':{'game':digest},'packageHash':digest}), encoding='utf-8')
    proc, url = start(binary, data)
    try:
        state = wait_state(url, lambda s: not s['busy'])
        assert state['canPlay'], state
        post(url, 'play')
        wait_state(url, lambda s: not s['busy'] and s['status']=='Игра запущена')
        started = time.monotonic();close(proc, url)
        # Reopen the exact same portable installation (must acquire lock).
        new, address = start(binary, data)
        try:
            close(new, address)
        finally:
            if new.poll() is None: new.terminate(); new.wait(timeout=5)
        marker = data / 'data' / 'child-alive'
        until = time.monotonic()+6
        while time.monotonic()<until and not marker.exists(): time.sleep(.05)
        assert marker.read_text()=='child-survived'
        print('Actual launcher closed, same portable path reopened, and started game survived shutdown; elapsed %.2fs' % (time.monotonic()-started))
    finally:
        if proc.poll() is None: proc.terminate(); proc.wait(timeout=5)


def verify_windows_process(binary, root):
    data=root/'portable Windows lifecycle'
    for _ in range(2):
        proc,url=start(binary,data)
        try: close(proc,url)
        finally:
            if proc.poll() is None: proc.terminate();proc.wait(timeout=5)
    print('Actual native Windows launcher quit during startup check and reopened same portable path.')


def capture(binary, root, chromium, out, no_sandbox=False):
    # Real fresh launcher + actual production GitHub check. No fixture release
    # dates or installed-game claims are inserted into the captured view.
    data=root/'fresh capture';proc,url=start(binary,data)
    try:
        state=wait_state(url,lambda s:not s['busy'])
        print('Capture real state:',state['status'],'platform:',state['platform'],'latest:',state['gameLatest'],state['launcherLatest'])
        out.mkdir(parents=True,exist_ok=True)
        for width,height,name in [(1040,750,'launcher-desktop.png'),(520,980,'launcher-compact.png')]:
            profile=root/('browser-'+str(width))
            cmd=[chromium,'--headless=new','--disable-gpu','--disable-dev-shm-usage','--no-first-run','--disable-background-networking','--hide-scrollbars','--force-device-scale-factor=1','--user-data-dir='+str(profile),f'--window-size={width},{height}','--virtual-time-budget=1500','--screenshot='+str((out/name).resolve()),url]
            if no_sandbox:cmd.insert(1,'--no-sandbox') # QA container only; never used in launcher.
            try: subprocess.run(cmd,check=True,timeout=30,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
            except subprocess.CalledProcessError as e: raise RuntimeError(e.stderr.decode(errors='replace')) from e
            blob=(out/name).read_bytes()
            assert blob[:8]==b'\x89PNG\r\n\x1a\n' and len(blob)>10000
            actual=struct.unpack('>II',blob[16:24]);assert actual==(width,height),actual
        receipt={'kind':'actual embedded launcher UI via native binary and headless Chromium render','platform':state['platform'],'status':state['status'],'launcherVersion':state['launcherVersion'],'gameLatest':state['gameLatest'],'launcherLatest':state['launcherLatest'],'gameLatestPublishedAt':state['gameLatestPublishedAt'],'launcherLatestPublishedAt':state['launcherLatestPublishedAt'],'releaseTag':state['releaseTag'],'checked':state['checked'],'freshInstallation':True,'screenshots':['launcher-desktop.png','launcher-compact.png']}
        (out/'receipt.json').write_text(json.dumps(receipt,ensure_ascii=False,indent=2),encoding='utf-8')
        close(proc,url)
    finally:
        if proc.poll() is None: proc.terminate(); proc.wait(timeout=5)


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    sys.stderr.reconfigure(encoding="utf-8", errors="backslashreplace")
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--binary',type=Path,required=True);p.add_argument('--capture',type=Path);p.add_argument('--chromium',default='chromium');p.add_argument('--qa-browser-no-sandbox',action='store_true')
    args=p.parse_args();binary=args.binary.resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix='single-launcher-qa-') as name:
        root=Path(name)
        if os.name=='nt': verify_windows_process(binary,root)
        else: verify_process(binary,root)
        if args.capture:capture(binary,root,args.chromium,args.capture.resolve(),args.qa_browser_no_sandbox)

if __name__=='__main__':main()
