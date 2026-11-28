"""Verify Windows resources and package contents without installing anything.
Run after build.ps1. An optional extracted-installer folder checks payload hashes.
"""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
from hashlib import sha256
import sys
import zipfile

root = Path(__file__).resolve().parents[1]
dist = root / "dist"
kernel = c.WinDLL("kernel32", use_last_error=True)
kernel.LoadLibraryExW.argtypes = [w.LPCWSTR, w.HANDLE, w.DWORD]
kernel.LoadLibraryExW.restype = w.HMODULE
kernel.FindResourceW.argtypes = [w.HMODULE, c.c_void_p, c.c_void_p]
kernel.FindResourceW.restype = c.c_void_p
kernel.SizeofResource.argtypes = [w.HMODULE, c.c_void_p]
kernel.SizeofResource.restype = w.DWORD
kernel.LoadResource.argtypes = [w.HMODULE, c.c_void_p]
kernel.LoadResource.restype = c.c_void_p
kernel.LockResource.argtypes = [c.c_void_p]
kernel.LockResource.restype = c.c_void_p
kernel.FreeLibrary.argtypes = [w.HMODULE]

def resource(path, kind, identifier):
    module = kernel.LoadLibraryExW(str(path), None, 2)
    assert module, (path, c.get_last_error())
    try:
        handle = kernel.FindResourceW(module, identifier, kind)
        assert handle, (path, kind, identifier, c.get_last_error())
        size = kernel.SizeofResource(module, handle)
        return c.string_at(kernel.LockResource(kernel.LoadResource(module, handle)), size)
    finally:
        kernel.FreeLibrary(module)

app = dist / "glitchline.exe"
vst_rel = Path("glitchline.vst3/Contents/x86_64-win/glitchline.vst3")
vst = dist / vst_rel
for file, manifest_id in [(app, 1), (vst, 2)]:
    manifest = resource(file, 24, manifest_id)
    assert b"Microsoft.Windows.Common-Controls" in manifest and b'6.0.0.0' in manifest
    print("[ok] common-controls manifest:", file.name)
icon = resource(app, 14, 1)
assert len(icon) > 16
print("[ok] standalone app icon embedded")
with zipfile.ZipFile(dist / "glitchline-1.0.0-vst3-windows-x64.zip") as z:
    assert z.read(vst_rel.as_posix()) == vst.read_bytes()
    assert z.read("glitchline.vst3/Contents/Resources/moduleinfo.json") == (dist / "glitchline.vst3/Contents/Resources/moduleinfo.json").read_bytes()
    assert z.testzip() is None
print("[ok] downloadable VST3 zip matches built binary and metadata")
if len(sys.argv) > 1:
    extracted = Path(sys.argv[1])
    pairs = [(app, extracted / "{app}/glitchline.exe"), (vst, extracted / "{commoncf64}/VST3" / vst_rel)]
    for original, installed in pairs:
        assert sha256(original.read_bytes()).digest() == sha256(installed.read_bytes()).digest(), installed
    for name in ["LICENSE", "THIRD_PARTY.txt"]:
        assert (extracted / "{app}" / name).read_bytes() == (root / name).read_bytes()
    print("[ok] installer payload matches app, VST3, and license notices")
