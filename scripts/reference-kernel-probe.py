#!/usr/bin/env python3
"""Compare VoxSurfer with a user-installed Vocal Rider ARM64 processing kernel.

No reference binary is copied or distributed. The scenarios supply independently
mapped coefficients, not a Waves host instance. Full wrapper/host equivalence is
outside this probe's scope. Run with Apple's ARM64 Python on Apple Silicon.
"""
import array
import ctypes
import math
import pathlib
import platform
import struct
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
REFERENCE = pathlib.Path('/Applications/Waves/Plug-Ins V16/Vocal Rider.bundle/Contents/MacOS/GenericMacArm.dylib')
TOLERANCE = 1e-5
DEFAULTS = dict(target=-21., vocal=0., music=0., minimum=-6., maximum=6., idle=0., output=0., spill=-48., manual=0.)
SCENARIOS = [
    dict(name='Default mono', rate=48000, channels=1, side=0),
    dict(name='Fast mono', rate=48000, channels=1, side=0, fast=True),
    dict(name='Active stereo', rate=48000, channels=2, side=0),
    dict(name='Music sidechain +6 dB', rate=48000, channels=1, side=1, music=6.),
    dict(name='Stereo music sidechain', rate=48000, channels=2, side=2, music=6.),
    dict(name='Output trim -3 dB', rate=48000, channels=1, side=0, output=-3.),
    dict(name='Asymmetric range -3/+9 dB', rate=48000, channels=1, side=0, minimum=-3., maximum=9.),
    dict(name='Fast stereo 96 kHz', rate=96000, channels=2, side=2, fast=True, music=3., output=2.),
]

def f32(x): return struct.unpack('<f', struct.pack('<f', x))[0]
def gain(x): return f32(10 ** (x / 20))
def square(x): return f32(x*x)
def decay(rate, ms): return f32(.367879441 ** (1 / (rate * ms * .001)))
def shelf(rate, f, g, low):
    a = 10 ** (g*.05); z = (a-1)/(a+1); alpha = -z if low else z
    h = (a-1)*.5 if low else (1-a)*.5; m = (a+1)*.5
    t = min(2*math.pi*f/rate, 3.14159259075794)
    pole = (alpha-math.cos(t))/(1-alpha*math.cos(t)+math.sqrt(1-alpha*alpha)*math.sin(t))
    b0, b1 = m+pole*h, h+pole*m
    return [f32(b1*b1*.5), f32(b0*b0*.5), f32(b0*b1), f32(pole*pole*.5), f32(pole)]

class Buffer(ctypes.Structure):
    _fields_ = [('data',ctypes.POINTER(ctypes.c_float)),('stride',ctypes.c_int),('reserved',ctypes.c_byte*20)]
class SideInfo(ctypes.Structure):
    _fields_ = [('reserved',ctypes.c_byte*40),('channels',ctypes.c_int)]
assert ctypes.sizeof(Buffer) == 32 and SideInfo.channels.offset == 40

def make_coefficients(s):
    rate=s['rate']; k=lambda ms:decay(rate,ms); offset=f32(.5*gain(s['minimum']))
    coefficients=(ctypes.c_float*48)()
    def put(offset,value): coefficients[offset//4]=value
    for start in (0x00,0x38):
        for index,value in enumerate(shelf(rate,100,-9,True)+shelf(rate,6500,-3,False)):
            put(start+index*4,value)
    weight=f32(f32(.1)*square(gain(s['music']))) if s['side'] and s['music']> -12.1 else 0
    for address,value in {
        0x60:k(.01),0x64:k(.01),0x68:1,0x6c:square(gain(-14-s['vocal'])),
        0x70:square(gain(s['spill'])) if s['spill']> -48 else 0,0x74:2/(rate*.05),
        0x78:square(gain(-42)),0x7c:square(k(1009)),0x80:square(k(5000)),0x84:square(f32(2-k(10 if s.get('fast') else 50))),
        0x28:square(gain(-42)),0x2c:square(k(2013)),0x30:square(k(5000)),0x34:square(f32(2-k(105))),
        0x88:square(gain(s['target'])),0x8c:weight,0x90:1/k(1000),0x94:k(.35 if s.get('fast') else .55),
        0x9c:f32(gain(s['idle'])-offset),0xa0:k(1205),0xa4:1/k(1205),
        0xa8:f32(gain(s['maximum'])-offset),0xac:offset,0xb0:gain(s['output']),0xb4:k(10),0xb8:k(50),
    }.items(): put(address,value)
    ctypes.cast(ctypes.byref(coefficients,0x98),ctypes.POINTER(ctypes.c_int))[0]=round(rate*(.05 if s.get('fast') else .5))
    states=(ctypes.c_float*48)();states[0x20//4]=square(gain(-42));states[0x54//4]=square(gain(-42))
    states[0x64//4]=1;states[0x6c//4]=1
    return coefficients,states

def signal(s):
    rate=s['rate']; count=rate*3
    channels=[array.array('f',[0.])*count for _ in range(s['channels']+s['side'])]
    for i in range(count):
        x=f32(.1778279410038923*math.sin(2*math.pi*1000*i/rate))
        if rate<=i<2*rate:x=f32(x*.25)
        if i>=int(rate*2.5):x=0
        channels[0][i]=x
        if s['channels']==2:
            channels[1][i]=f32(x*.6+.018*math.sin(2*math.pi*650*i/rate)) if i<int(rate*2.5) else 0
        for ch in range(s['side']):
            amplitude=.04 if i<rate else .16
            channels[s['channels']+ch][i]=f32(amplitude*math.sin(2*math.pi*(330+ch*170)*i/rate))
    return channels

SOURCE=r'''
#include "RiderEngine.h"
#include <algorithm>
#include <fstream>
#include <vector>
int main(int argc,char** argv) {
  if(argc!=3)return 1;
  std::ifstream input(argv[1],std::ios::binary);std::ofstream output(argv[2],std::ios::binary);
  int header[4];float values[9];int fast;
  input.read(reinterpret_cast<char*>(header),sizeof(header));input.read(reinterpret_cast<char*>(values),sizeof(values));input.read(reinterpret_cast<char*>(&fast),sizeof(fast));
  const int rate=header[0],channels=header[1],sides=header[2],count=header[3];
  voxsurfer::Settings s;s.target=values[0];s.vocalSensitivity=values[1];s.musicSensitivity=values[2];
  s.minimum=values[3];s.maximum=values[4];s.idle=values[5];s.output=values[6];s.spill=values[7];s.fast=fast!=0;
  std::vector<std::vector<float>> audio(channels+sides,std::vector<float>(count));
  for(auto& channel:audio)input.read(reinterpret_cast<char*>(channel.data()),count*sizeof(float));
  if(!input)return 2;
  voxsurfer::RiderEngine engine;engine.prepare(rate);
  for(int offset=0;offset<count;offset+=127) {
    float* main[2]={audio[0].data()+offset,channels==2?audio[1].data()+offset:nullptr};
    const float* side[2]={sides?audio[channels].data()+offset:nullptr,sides==2?audio[channels+1].data()+offset:nullptr};
    engine.process(main,channels,std::min(127,count-offset),sides?side:nullptr,sides,s);
  }
  for(int ch=0;ch<channels;++ch)output.write(reinterpret_cast<char*>(audio[ch].data()),count*sizeof(float));
  return output?0:3;
}'''

def run_scenario(s, directory, library):
    s={**DEFAULTS,**s}; count=s['rate']*3; channels=signal(s)
    with (directory/'input.bin').open('wb') as stream:
        stream.write(struct.pack('<4i9fi',s['rate'],s['channels'],s['side'],count,
            *(s[key] for key in DEFAULTS),int(s.get('fast',False))))
        for channel in channels:channel.tofile(stream)
    subprocess.run([str(directory/'render'),str(directory/'input.bin'),str(directory/'output.bin')],check=True)
    actual=array.array('f');actual.frombytes((directory/'output.bin').read_bytes())
    native_inputs=[(ctypes.c_float*count).from_buffer(channel) for channel in channels]
    native_outputs=[(ctypes.c_float*count)() for _ in range(s['channels'])]
    input_descriptors=(Buffer*len(channels))(*(Buffer(channel,1) for channel in native_inputs))
    output_descriptors=(Buffer*s['channels'])(*(Buffer(channel,1) for channel in native_outputs))
    coefficients,states=make_coefficients(s);consumed=ctypes.c_int();side_info=SideInfo();side_info.channels=s['side']
    function=library.ProcessFuncS if s['channels']==2 else library.ProcessFuncM
    function.argtypes=[ctypes.POINTER(Buffer),ctypes.c_int,ctypes.c_int,ctypes.POINTER(Buffer),ctypes.c_int,
        ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_float),ctypes.POINTER(ctypes.c_float),ctypes.c_void_p,ctypes.c_void_p]
    function.restype=None
    function(input_descriptors,len(channels),count,output_descriptors,s['channels'],ctypes.byref(consumed),coefficients,states,
        None,ctypes.byref(side_info) if s['side'] else None)
    errors=[abs(actual[ch*count+i]-native_outputs[ch][i]) for ch in range(s['channels']) for i in range(count)]
    maximum=max(errors);rms=math.sqrt(sum(e*e for e in errors)/len(errors));passed=consumed.value==count and all(math.isfinite(e) for e in errors) and maximum<=TOLERANCE
    print(f"{'PASS' if passed else 'FAIL'} {s['name']}: {len(errors)} samples, max {maximum:.9g}, RMS {rms:.9g}",flush=True)
    return passed

if sys.platform!='darwin' or platform.machine()!='arm64':
    raise SystemExit('Run on Apple Silicon: arch -arm64 /usr/bin/python3 scripts/reference-kernel-probe.py')
if not REFERENCE.is_file():raise SystemExit('Install the reference plugin locally before running this optional probe.')
with tempfile.TemporaryDirectory(prefix='voxsurfer-reference-') as directory:
    directory=pathlib.Path(directory);(directory/'render.cpp').write_text(SOURCE)
    subprocess.run(['clang++','-arch','arm64','-std=c++17','-O2','-I'+str(ROOT/'Source'),str(directory/'render.cpp'),'-o',str(directory/'render')],check=True)
    library=ctypes.CDLL(str(REFERENCE))
    results=[run_scenario(s,directory,library) for s in SCENARIOS]
if not all(results):raise SystemExit('A reference comparison exceeded tolerance; investigate before claiming equivalence.')
print(f'PASS {len(results)} recovered-kernel scenarios. Full wrapper, automation and all settings remain unverified.')
