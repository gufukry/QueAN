#!/usr/bin/env python3
"""Offline differential test of original AArch64 coordinate/bone acquisition.
Uses fixture-only ioctl replacement: no Android process or actual ioctl runs.
Requires unicorn and pyelftools, and a compiled reader_runner.cpp.
"""
import argparse,hashlib,json,pathlib,random,struct,subprocess,sys
from verify_filter import Oracle,P,U,F,NAN
from unicorn.arm64_const import *
MASK=(1<<64)-1
ACTOR=0x40000000
MESH=0x50000000
BONES=0x70000000
COMP=0x60000000
INDICES=[9,6,3,21,44,22,45,23,46,68,72,69,73,70,74]
OFFSETS=[0xe30,0xe20,0x328]
SHA='505f0048dd0dc52d4105dc952e353de8b9a0e7611242021694e9716ed4f4e784'

class ReaderOracle(Oracle):
 def hook(self,u,pc,size,data):
  if pc==0x2effe0:
   request=self.reg(1)
   if request!=(0x259 if self.mode==1 else 0x801):raise AssertionError(('ioctl mode',request,self.mode))
   args=self.reg(2);a,dest,n=self.q(args+8),self.q(args+16),self.q(args+24)
   self.reads.append((a,n));ok=False
   for base,blob in self.segments.items():
    if base<=a and a-base+n<=len(blob):u.mem_write(dest,blob[a-base:a-base+n]);ok=True;break
   u.reg_write(UC_ARM64_REG_X0,0 if ok else 1)
  elif pc==0x262de0:u.reg_write(UC_ARM64_REG_X0,self.insert(self.q(self.reg(1))))
  elif pc==0x263218:
   key=self.q(self.reg(1));self.nodes.pop(key,None);self.link()
  else:return super().hook(u,pc,size,data)
  u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
 def run(self,c):
  self.ctx=0x2000000;self.bucket=0x2000100;self.next=0x2100000;self.nodes={}
  self.u.mem_write(self.ctx,bytes(0x1000));self.putq(self.ctx,self.bucket);self.link()
  for key,e in c['cache'].items():self.u.mem_write(self.insert(key)+24,P('QqB',*e))
  self.mode=c['mode'];self.segments=c['segments'];self.reads=[]
  reader=0x2000400;self.putq(0x302f48,reader);self.u.mem_write(reader,P('16xii8xB',7,123,self.mode))
  out=0x2010000;flag=0x2010100;self.u.mem_write(out,bytes([0xa5])*0x200)
  kind=c['kind'];a=c['address']
  if kind==0:pc=0x262230;args=[reader,a,out]
  elif kind==1:pc=0x261db0;args=[reader,a,out,flag]
  elif kind==2:pc=0x260d4c;args=[reader,a,out,flag]
  elif kind==3:pc=0x262cac;args=[reader,a];self.u.reg_write(UC_ARM64_REG_X8,out)
  elif kind==4:pc=0x261f4c;args=[self.ctx,reader,a,c['now']&MASK]
  else:raise AssertionError(kind)
  for i,x in enumerate(args):self.u.reg_write(UC_ARM64_REG_X0+i,x)
  self.u.reg_write(UC_ARM64_REG_SP,0x11ff000);self.u.reg_write(UC_ARM64_REG_LR,self.ret)
  self.u.emu_start(pc,self.ret,count=1000000)
  if self.u.reg_read(UC_ARM64_REG_PC)!=self.ret:raise RuntimeError('instruction budget exhausted')
  if kind==0:result=P('B',self.reg(0)&255)+bytes(self.u.mem_read(out,180))
  elif kind in [1,2]:result=bytes(self.u.mem_read(flag,1))+bytes(self.u.mem_read(out,12))
  elif kind==3:result=bytes(self.u.mem_read(out,26))
  else:
   result=P('QI',self.reg(0),len(self.nodes))
   for key,node in sorted(self.nodes.items()):result+=P('Q',key)+bytes(self.u.mem_read(node+24,17))
  return result,self.reads

def case(label,kind=0,address=MESH,segments=None,cache=None,now=1000000000,mode=1):
 return dict(label=label,kind=kind,address=address,segments=segments or {},cache=cache or {},now=now,mode=mode)
def descriptor(data=BONES,count=75,capacity=75):return P('Qii',data,count,capacity)
def transform(q=(0.,0.,0.,1.),translation=(0.,0.,0.),scale=(1.,1.,1.)):
 return P('10f',*q,*translation,*scale)
def bone_segments(mesh=MESH,component=None,local=None):
 d={mesh+0x580:descriptor(),mesh+0x1e0:component or transform()}
 for i in INDICES:d[BONES+48*i]=transform(translation=local or (float(i),float(i*2),float(i*3)))
 return d

def make_cases():
 cases=[case('identity bones',segments=bone_segments())]
 for mode in [0,1,2]:cases.append(case(f'ioctl mode {mode}',segments=bone_segments(),mode=mode))
 for i in range(10):
  for value in [NAN,float('inf'),-float('inf'),0.,0.001,-0.001]:
   v=[0.,0.,0.,1.,0.,0.,0.,1.,1.,1.];v[i]=value
   cases.append(case(f'component field {i}={value}',segments=bone_segments(component=P('10f',*v))))
 for w in [.5,2.,F(.50000006),F(1.9999999)]:
  cases.append(case(f'quaternion norm boundary {w}',segments=bone_segments(component=transform(q=(0,0,0,w)))))
 for missing in list(bone_segments()):
  d=bone_segments();del d[missing];cases.append(case(f'missing read {missing:#x}',segments=d))
 for i in INDICES:
  for axis in range(3):
   d=bone_segments();t=[1.,2.,3.];t[axis]=NAN;d[BONES+48*i]=transform(translation=t)
   cases.append(case(f'nonfinite local {i}/{axis}',segments=d))
 # Bone rotation and scale are deliberately ignored by the original.
 d=bone_segments()
 for i in INDICES:d[BONES+48*i]=transform(q=(NAN,NAN,NAN,NAN),translation=(1,2,3),scale=(NAN,NAN,NAN))
 cases.append(case('ignored bone rotation/scale',segments=d))
 d=bone_segments(component=transform(scale=(3e38,3e38,3e38)),local=(3e38,3e38,3e38))
 cases.append(case('world transform overflow zeros whole output',segments=d))
 # Mesh descriptor: tag stripping, inclusive pointer/count/capacity bounds.
 for ptr in [0,0x10000000,0x10000001,0x7f800001,0xffffffffff,0x10000000000,0xab00000050000000]:
  normalized=ptr&0x00ffffffffffffff
  cases.append(case(f'mesh pointer {ptr:#x}',3,ptr,{normalized+0x580:descriptor()}))
 for boneptr in [0,0x10000000,0x10000001,0x7f800001,0xffffffffff,0x10000000000,0xab00000070000000]:
  cases.append(case(f'bone pointer {boneptr:#x}',3,segments={MESH+0x580:descriptor(boneptr)}))
 for count in [-1,0,74,75,1024,1025]:
  for cap in [-1,count-1,count,2048,2049]:
   cases.append(case(f'bone bounds {count}/{cap}',3,segments={MESH+0x580:descriptor(count=count,capacity=cap)}))
 # Primary read versus the stricter fallback wrapper.
 for kind in [1,2]:
  for p in [(1.,2.,3.),(0.,0.,-90000.),(0.,0.,-50000.),(.01,0.,-50000.),(0.,0.,-1000.),(0.,0.,-1000.01),(NAN,0,0),(float('inf'),0,0),(3.4028234663852886e38,0,0)]:
   for fallback in [None,(7.,8.,9.),(0.,0.,-90000.)]:
    d={ACTOR+0x338:P('Q',COMP),COMP+0x1f0:P('3f',*p)}
    if fallback is not None:d.update({ACTOR+0x198:P('Q',COMP+0x1000),COMP+0x1000+0x134:P('3f',*fallback)})
    cases.append(case(f'position kind={kind}/{p}/fallback={fallback}',kind,ACTOR,d))
  for component in [0,0x10000000,0x10000001,0x7f800001,0xffffffffff,0x10000000000,0xab00000060000000]:
   d={ACTOR+0x338:P('Q',component),(component&0x00ffffffffffffff)+0x1f0:P('3f',1,2,3)}
   cases.append(case(f'position pointer kind={kind}/{component:#x}',kind,ACTOR,d))
  cases.append(case(f'zero read address {kind}',kind,(-0x338)&MASK))
 # Sticky mesh selection, including exact 121 ms transition.
 for present in [False,True]:
  for good0 in [False,True]:
   for good1 in [False,True]:
    d={ACTOR+OFFSETS[1]:P('Q',MESH+0x10000),MESH+0x10000+0x580:descriptor(count=75 if good1 else 74)}
    if present:d.update({ACTOR+OFFSETS[0]:P('Q',MESH),MESH+0x580:descriptor(count=75 if good0 else 74)})
    for age in [-1,0,120999999,121000000,121000001,1000000000]:
     cases.append(case(f'mesh sticky present={present}/good={good0},{good1}/age={age}',4,ACTOR,d,{ACTOR:(MESH,1000000000,True)},1000000000+age))
 for cache in [{},{ACTOR:(MESH,1,True)}]:cases.append(case('mesh no pointers erases entry',4,ACTOR,cache=cache))
 rng=random.Random(0x262230)
 for i in range(250):
  q=tuple(F(rng.uniform(-1,1)) for _ in range(4));t=tuple(F(rng.uniform(-1e5,1e5)) for _ in range(3));s=tuple(F(rng.uniform(-3,3)) for _ in range(3))
  d=bone_segments(component=transform(q,t,s))
  for b in INDICES:d[BONES+b*48]=transform(translation=tuple(F(rng.uniform(-200,200)) for _ in range(3)))
  cases.append(case(f'random transform {i}',segments=d))
 return cases

def encode(cases):
 blob=P('I',len(cases))
 for c in cases:
  blob+=P('BBQqI',c['kind'],c['mode'],c['address'],c['now'],len(c['segments']))
  for address,data in c['segments'].items():blob+=P('QI',address,len(data))+data
  blob+=P('I',len(c['cache']))
  for key,e in c['cache'].items():blob+=P('QQqB',key,*e)
 return blob

def decode(raw,cases):
 out=[];off=0
 for _ in cases:
  n=U('I',raw[off:off+4])[0];off+=4;result=raw[off:off+n];off+=n
  n=U('I',raw[off:off+4])[0];off+=4;trace=[]
  for i in range(n):trace.append(U('QQ',raw[off:off+16]));off+=16
  out.append((result,trace))
 assert off==len(raw),(off,len(raw))
 return out

def main():
 ap=argparse.ArgumentParser();ap.add_argument('sample');ap.add_argument('--runner',required=True);ap.add_argument('--report');args=ap.parse_args()
 sha=hashlib.sha256(pathlib.Path(args.sample).read_bytes()).hexdigest();assert sha==SHA,'unexpected sample'
 cases=make_cases();expected=decode(subprocess.check_output([args.runner],input=encode(cases)),cases)
 oracle=ReaderOracle(args.sample);failed=[]
 for i,c in enumerate(cases):
  got=oracle.run(c)
  if got!=expected[i]:
   failed.append(c['label']);print('FAIL',i,c['label'],'result',got[0]==expected[i][0],'trace',got[1]==expected[i][1])
   if got[0]!=expected[i][0]:
    for off,(x,y) in enumerate(zip(got[0],expected[i][0])):
     if x!=y:print('first byte mismatch',off,hex(x),hex(y));break
   if got[1]!=expected[i][1]:print('traces',got[1],expected[i][1])
   if len(failed)>=5:break
 report=dict(sample_sha256=sha,cases=len(cases),failed=failed,comparison='byte-exact output, mesh cache semantic fields, and ordered read(address,size) traces',entries=['0x262230','0x261DB0','0x260D4C','0x262CAC','0x261F4C'],substitutions=['fixture-only ioctl','STL mesh cache insertion/erase'])
 print(json.dumps(report,indent=2))
 if args.report:pathlib.Path(args.report).write_text(json.dumps(report,indent=2)+'\n')
 return bool(failed)
if __name__=='__main__':sys.exit(main())
