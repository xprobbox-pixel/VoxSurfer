#!/usr/bin/env python3
"""Compare VoxSurfer's recovered math with a user-installed Vocal Rider kernel.

The reference binary is never copied or distributed. Requires macOS Apple Silicon
and clang++. This probe exercises the kernel with independently supplied default
coefficients; it does not establish full Waves host/wrapper equivalence.
"""
import array, ctypes, math, pathlib, platform, struct, subprocess, sys, tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
REFERENCE = pathlib.Path('/Applications/Waves/Plug-Ins V16/Vocal Rider.bundle/Contents/MacOS/GenericMacArm.dylib')
RATE = 48000
COUNT = RATE * 3

def f32(x): return struct.unpack('<f', struct.pack('<f', x))[0]
def gain(x): return f32(10 ** (x / 20))
def k(ms): return f32(.367879441 ** (1 / (RATE * ms * .001)))
def square(x): return f32(x*x)
def shelf(f, g, low):
    a = 10 ** (g*.05); z = (a-1)/(a+1); alpha = -z if low else z
    h = (a-1)*.5 if low else (1-a)*.5; m = (a+1)*.5
    t = min(2*math.pi*f/RATE, 3.14159259075794)
    pole = (alpha-math.cos(t))/(1-alpha*math.cos(t)+math.sqrt(1-alpha*alpha)*math.sin(t))
    b0, b1 = m+pole*h, h+pole*m
    return [f32(b1*b1*.5), f32(b0*b0*.5), f32(b0*b1), f32(pole*pole*.5), f32(pole)]

if sys.platform != 'darwin' or platform.machine() != 'arm64':
    raise SystemExit('Run on Apple Silicon: arch -arm64 /usr/bin/python3 scripts/reference-kernel-probe.py')
if not REFERENCE.is_file(): raise SystemExit('Install the reference plugin locally before running this optional probe.')
source = r'''
#include "RiderEngine.h"
#include <cmath>
#include <fstream>
int main(int argc,char** argv) {
  voxsurfer::RiderEngine engine;engine.prepare(48000);
  voxsurfer::Settings settings;
  std::ofstream file(argv[1],std::ios::binary);
  for(int i=0;i<48000*3;++i) {
    float input=static_cast<float>(.1778279410038923*std::sin(6.283185307179586*1000*i/48000));
    if(i>=48000 && i<96000) input*=.25f;
    if(i>=120000) input=0;
    float* channel=&input;engine.process(&channel,1,1,nullptr,0,settings);
    file.write(reinterpret_cast<char*>(&input),sizeof(input));
  }
}'''
with tempfile.TemporaryDirectory(prefix='voxsurfer-reference-') as directory:
    directory = pathlib.Path(directory)
    (directory/'render.cpp').write_text(source)
    subprocess.run(['clang++','-arch','arm64','-std=c++17','-O2','-I'+str(ROOT/'Source'),str(directory/'render.cpp'),'-o',str(directory/'render')],check=True)
    subprocess.run([str(directory/'render'),str(directory/'audio.bin')],check=True)
    actual = array.array('f'); actual.frombytes((directory/'audio.bin').read_bytes())

class Buffer(ctypes.Structure):
    _fields_ = [('data',ctypes.POINTER(ctypes.c_float)),('stride',ctypes.c_int),('reserved',ctypes.c_byte*20)]
coefficients = (ctypes.c_float * 48)()
def put(offset, value): coefficients[offset//4] = value
for start in (0x00,0x38):
    for index, value in enumerate(shelf(100,-9,True)+shelf(6500,-3,False)):
        put(start+index*4,value)
for offset,value in {
    0x60:k(.01),0x64:k(.01),0x68:1,0x6c:square(gain(-14)),0x70:0,0x74:2/(RATE*.05),
    0x78:square(gain(-42)),0x7c:square(k(1009)),0x80:square(k(5000)),0x84:square(f32(2-k(50))),
    0x28:square(gain(-42)),0x2c:square(k(2013)),0x30:square(k(5000)),0x34:square(f32(2-k(105))),
    0x88:square(gain(-21)),0x8c:0,0x90:1/k(1000),0x94:k(.55),
    0x9c:1-.5*gain(-6),0xa0:k(1205),0xa4:1/k(1205),0xa8:gain(6)-.5*gain(-6),0xac:.5*gain(-6),
    0xb0:1,0xb4:k(10),0xb8:k(50),
}.items(): put(offset,value)
ctypes.cast(ctypes.byref(coefficients,0x98),ctypes.POINTER(ctypes.c_int))[0]=RATE//2
states=(ctypes.c_float*48)();states[0x20//4]=square(gain(-42));states[0x54//4]=square(gain(-42))
states[0x64//4]=1;states[0x6c//4]=1
inputs=(ctypes.c_float*COUNT)();outputs=(ctypes.c_float*COUNT)()
for i in range(COUNT):
    x=f32(.1778279410038923*math.sin(2*math.pi*1000*i/RATE))
    if RATE<=i<2*RATE:x=f32(x*.25)
    if i>=120000:x=0
    inputs[i]=x
input_desc=Buffer(inputs,1);output_desc=Buffer(outputs,1);consumed=ctypes.c_int()
function=ctypes.CDLL(str(REFERENCE)).ProcessFuncM
function.argtypes=[ctypes.POINTER(Buffer),ctypes.c_int,ctypes.c_int,ctypes.POINTER(Buffer),ctypes.c_int,
                   ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_float),ctypes.POINTER(ctypes.c_float),ctypes.c_void_p,ctypes.c_void_p]
function.restype=None
function(ctypes.byref(input_desc),1,COUNT,ctypes.byref(output_desc),1,ctypes.byref(consumed),coefficients,states,None,None)
errors=[abs(a-b) for a,b in zip(actual,outputs)]
maximum=max(errors);rms=math.sqrt(sum(e*e for e in errors)/COUNT)
print(f'Reference samples: {consumed.value}; maximum absolute error: {maximum:.9g}; RMS error: {rms:.9g}')
if consumed.value!=COUNT or maximum>2e-4:raise SystemExit('Reference comparison exceeded tolerance; investigate before claiming equivalence.')
print('PASS recovered default mono kernel equations (3 seconds, gain steps and silence). Full wrapper and host behavior remain unverified.')
