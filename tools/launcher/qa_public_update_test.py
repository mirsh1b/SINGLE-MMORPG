"""Local unit regression of the hosted Windows-only QA cleanup boundary.
No process is created/stopped; Windows handle calls use a recording double.
"""
import ctypes
from pathlib import Path
import tempfile
import unittest
from unittest.mock import Mock, patch

from qa_public_update import stop_owned_windows_process


class KernelDouble:
    def __init__(self, process_path, already_exited=False):
        self.OpenProcess = Mock(return_value=123)
        self.QueryFullProcessImageNameW = Mock(side_effect=lambda h, flags, buf, size: self.query(h, buf, process_path))
        self.WaitForSingleObject = Mock(side_effect=[0] if already_exited else [258, 0])
        self.TerminateProcess = Mock(return_value=True)
        self.CloseHandle = Mock(return_value=True)

    @staticmethod
    def query(h, buf, process_path):
        assert h == 123
        buf.value = str(process_path)
        return True


class CleanupTest(unittest.TestCase):
    def test_same_file_alias_only(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td);exe = root/'owned.exe';exe.write_bytes(b'QA file');alias=root/'alias.exe';alias.hardlink_to(exe)
            kernel=KernelDouble(alias)
            with patch.object(ctypes,'WinDLL',return_value=kernel,create=True): stop_owned_windows_process(77,exe)
            kernel.OpenProcess.assert_called_once_with(0x1000|0x0001|0x00100000,False,77)
            kernel.TerminateProcess.assert_called_once_with(123,0)
            kernel.WaitForSingleObject.assert_any_call(123,5000)
            kernel.CloseHandle.assert_called_once_with(123)

    def test_mismatch_refused(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);exe=root/'owned.exe';other=root/'unrelated.exe';exe.write_bytes(b'QA');other.write_bytes(b'unrelated')
            kernel=KernelDouble(other)
            with patch.object(ctypes,'WinDLL',return_value=kernel,create=True):
                with self.assertRaisesRegex(RuntimeError,'refusing cleanup'): stop_owned_windows_process(77,exe)
            kernel.TerminateProcess.assert_not_called();kernel.CloseHandle.assert_called_once_with(123)

    def test_exited_process_not_touched(self):
        kernel=KernelDouble('not-accessed.exe',already_exited=True)
        with patch.object(ctypes,'WinDLL',return_value=kernel,create=True): stop_owned_windows_process(77,Path('owned.exe'))
        kernel.QueryFullProcessImageNameW.assert_not_called();kernel.TerminateProcess.assert_not_called();kernel.CloseHandle.assert_called_once_with(123)


if __name__=='__main__':unittest.main()
