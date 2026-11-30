#!/usr/bin/env python3
"""Instantiate the built AU in this process; never installs/registers it globally."""
import ctypes as C
import json
import pathlib
import plistlib
import sys

bundle = pathlib.Path(sys.argv[1]).resolve()
info = plistlib.loads((bundle / 'Contents/Info.plist').read_bytes())
component = info['AudioComponents'][0]
library = C.CDLL(str(bundle / 'Contents/MacOS' / info['CFBundleExecutable']))
audio = C.CDLL('/System/Library/Frameworks/AudioToolbox.framework/AudioToolbox')
core = C.CDLL('/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation')

class Description(C.Structure):
    _fields_ = [(name, C.c_uint32) for name in ('type', 'subtype', 'manufacturer', 'flags', 'mask')]

def fourcc(value):
    return int.from_bytes(value.encode('ascii'), 'big')

core.CFStringCreateWithCString.argtypes = [C.c_void_p, C.c_char_p, C.c_uint32]
core.CFStringCreateWithCString.restype = C.c_void_p
core.CFRelease.argtypes = [C.c_void_p]
audio.AudioComponentRegister.argtypes = [C.POINTER(Description), C.c_void_p, C.c_uint32, C.c_void_p]
audio.AudioComponentRegister.restype = C.c_void_p
audio.AudioComponentInstanceNew.argtypes = [C.c_void_p, C.POINTER(C.c_void_p)]
audio.AudioComponentInstanceNew.restype = C.c_int32
for name in ('AudioUnitInitialize', 'AudioUnitUninitialize', 'AudioComponentInstanceDispose'):
    getattr(audio, name).argtypes = [C.c_void_p]
    getattr(audio, name).restype = C.c_int32

description = Description(*(fourcc(component[k]) for k in ('type', 'subtype', 'manufacturer')), 0, 0)
name = core.CFStringCreateWithCString(None, b'VoxSurfer local validation', 0x08000100)
factory = C.cast(getattr(library, component['factoryFunction']), C.c_void_p)
registered = audio.AudioComponentRegister(C.byref(description), name, component['version'], factory)
core.CFRelease(name)
if not registered:
    raise RuntimeError('Process-local component registration failed')
instance = C.c_void_p()
results = {'instantiate': audio.AudioComponentInstanceNew(registered, C.byref(instance))}
if instance:
    results['initialize'] = audio.AudioUnitInitialize(instance)
    results['uninitialize'] = audio.AudioUnitUninitialize(instance)
    results['dispose'] = audio.AudioComponentInstanceDispose(instance)
print(json.dumps(results, indent=2))
sys.exit(0 if len(results) == 4 and all(v == 0 for v in results.values()) else 1)
