"""After publication, exercise the previously released Windows launcher against
real public stable URLs, in an isolated portable directory only.
"""
import ctypes
from ctypes import wintypes
import hashlib
import json
from pathlib import Path
import shutil
import sys
import tempfile
import time
import urllib.request

from qa_process import start, wait_state, post, close

OLD_HASH = 'b574f74b5c48b9904daa013c93958179e75b6fb564030f6e7f587db3fc6ebf41'
OLD_URL = 'https://github.com/mirsh1b/SINGLE-MMORPG/releases/download/v0.1.0/SINGLE-MMORPG-Launcher.exe'


def sha(path):
    with path.open('rb') as f: return hashlib.file_digest(f, 'sha256').hexdigest()


def require(ok, message):
    if not ok: raise RuntimeError(message)


def stop_owned_windows_process(pid, expected_exe):
    # Hold a single process HANDLE across identity check and termination, so
    # PID reuse cannot target a different process. samefile resolves Windows
    # short/long path aliases (e.g. RUNNER~1 vs runneradmin) without string hacks.
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
    k.OpenProcess.restype = wintypes.HANDLE
    k.QueryFullProcessImageNameW.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.LPWSTR, ctypes.POINTER(wintypes.DWORD)]
    k.QueryFullProcessImageNameW.restype = wintypes.BOOL
    k.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
    k.WaitForSingleObject.restype = wintypes.DWORD
    k.TerminateProcess.argtypes = [wintypes.HANDLE, wintypes.UINT]
    k.TerminateProcess.restype = wintypes.BOOL
    k.CloseHandle.argtypes = [wintypes.HANDLE]
    k.CloseHandle.restype = wintypes.BOOL
    # PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE
    h = k.OpenProcess(0x1000 | 0x0001 | 0x00100000, False, pid)
    if not h:
        if ctypes.get_last_error() == 87: return  # the receipt child already exited
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        if k.WaitForSingleObject(h, 0) == 0: return
        value = ctypes.create_unicode_buffer(32768)
        n = wintypes.DWORD(len(value))
        if not k.QueryFullProcessImageNameW(h, 0, value, ctypes.byref(n)):
            raise ctypes.WinError(ctypes.get_last_error())
        require(Path(value.value).samefile(expected_exe), 'Receipt child executable differs; refusing cleanup')
        if not k.TerminateProcess(h, 0) and k.WaitForSingleObject(h,0) != 0:
            raise ctypes.WinError(ctypes.get_last_error())
        require(k.WaitForSingleObject(h, 5000) == 0, 'Owned QA replacement did not terminate')
    finally:
        k.CloseHandle(h)


def main():
    sys.stdout.reconfigure(encoding='utf-8', errors='backslashreplace')
    manifest = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8'))
    game = manifest['game']['platforms']['windows-x86_64']
    launcher = manifest['launcher']['platforms']['windows-x86_64']
    require(manifest['game']['version']=='0.1.1' and manifest['launcher']['version']=='0.1.3','Wrong candidate manifest')
    # Only owned files/processes in this fresh hosted-runner QA directory.
    with tempfile.TemporaryDirectory(prefix='single-public-update-') as name:
        root = Path(name); binary = root/'SINGLE-MMORPG-Launcher.exe'; data = root/'portable'
        with urllib.request.urlopen(OLD_URL, timeout=60) as r, binary.open('wb') as f: shutil.copyfileobj(r,f)
        require(sha(binary)==OLD_HASH,'Old published EXE digest mismatch')
        proc, url = start(binary, data)
        new_pid = None
        try:
            for i in range(5):
                state = wait_state(url,lambda s:not s['busy'],timeout=25)
                if state['gameLatest']=='0.1.1' and state['launcherLatest']=='0.1.3' and state['canInstall'] and state['canSelfUpdate']: break
                if i==4: raise RuntimeError(f'Previous public launcher did not discover stable release: {state}')
                time.sleep(3);post(url,'check')
            sentinel = data/'data'/'save-sentinel.txt';sentinel.write_text('existing portable save',encoding='utf-8')
            post(url,'install')
            state=wait_state(url,lambda s:not s['busy'],timeout=180)
            require(state['canPlay'] and state['gameVersion']=='0.1.1',f'Public game install failed: {state}')
            pointer=json.loads((data/'installed-game.json').read_text(encoding='utf-8'))
            require(pointer['packageHash']==game['sha256'] and pointer['entrypoint']==game['entrypoint'] and pointer['files']==game['files'],'Installed public package differs from release manifest')
            require(sentinel.read_text()=='existing portable save','Existing portable save changed')
            post(url,'self')
            require(proc.wait(timeout=180)==0,'Old launcher did not exit after scheduling public self-update')
            until=time.monotonic()+65
            while time.monotonic()<until:
                for receipt in root.glob('.launcher-next-*/boot-ready'):
                    try: info=json.loads(receipt.read_text())
                    except (OSError,ValueError): continue
                    if info.get('version')=='0.1.3' and int(info.get('pid',0))>0:
                        new_pid=int(info['pid']);break
                if new_pid:break
                time.sleep(.2)
            require(new_pid and sha(binary)==launcher['sha256'],'Updated EXE/boot receipt mismatch')
            require(sha(root/('.launcher-prev-'+binary.name))==OLD_HASH,'Previous launcher backup mismatch')
            require(sentinel.read_text()=='existing portable save','Self-update changed save')
            print('PUBLIC_UPDATE CHECKS PASS: actual old 0.1.2 discovered 0.1.1/0.1.3 from live stable API, downloaded/verified/installed real game, downloaded/replaced launcher, new version booted, previous EXE and save preserved.',flush=True)
        finally:
            if proc.poll() is None:
                try: close(proc,url)
                except Exception: proc.terminate();proc.wait(timeout=5)
            if new_pid:
                # The helper intentionally launches its child without inherited
                # stdout, so use a checked PID+path for test-only cleanup.
                stop_owned_windows_process(new_pid, binary)
            time.sleep(1)
    print('PUBLIC_UPDATE PASS: all actual updater checks and isolated QA cleanup passed.',flush=True)

if __name__=='__main__':main()
