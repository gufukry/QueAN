#!/usr/bin/env python3
"""Differentially execute original ARM64 instructions vs rebuilt C++17.
No original entrypoint, network, Android process or actual ioctl is executed.
Only allocation/hash insertion/erase, memset and hypotf are substituted.
Usage: python verify_filter.py /path/to/original.elf --runner ./filter_runner
"""
import argparse,ctypes,hashlib,json,math,pathlib,random,struct,subprocess,sys
from unicorn import Uc,UC_ARCH_ARM64,UC_MODE_ARM,UC_HOOK_CODE
from unicorn.arm64_const import *
from elftools.elf.elffile import ELFFile
P=lambda f,*v:struct.pack('<'+f,*v)
U=lambda f,b:struct.unpack('<'+f,b)
F=lambda v:U('f',P('f',v))[0]
NAN=U('f',P('I',0x7fc00000))[0]
class Oracle:
 def __init__(self,path):
  self.u=Uc(UC_ARCH_ARM64,UC_MODE_ARM)
  self.u.mem_map(0,0x310000)
  with open(path,'rb') as f:
   for s in ELFFile(f).iter_segments():
    if s['p_type']=='PT_LOAD':self.u.mem_write(s['p_vaddr'],s.data())
  self.u.mem_map(0x1000000,0x200000)
  self.u.mem_map(0x2000000,0x400000)
  self.u.mem_map(0x3000000,0x1000)
  self.u.reg_write(UC_ARM64_REG_TPIDR_EL0,0x1000000)
  self.ret=0x3000000
  lib=ctypes.CDLL('/usr/lib/libSystem.B.dylib' if sys.platform=='darwin' else 'libm.so.6')
  self.hypot=lib.hypotf;self.hypot.argtypes=[ctypes.c_float,ctypes.c_float];self.hypot.restype=ctypes.c_float
  self.u.hook_add(UC_HOOK_CODE,self.hook)
 def reg(self,i):return self.u.reg_read(UC_ARM64_REG_X0+i)
 def q(self,a):return U('Q',self.u.mem_read(a,8))[0]
 def putq(self,a,x):self.u.mem_write(a,P('Q',x))
 def link(self):
  # One bucket: all keys form a normal original-libc++ chain.
  nodes=list(self.nodes.values())
  for i,a in enumerate(nodes):self.putq(a,nodes[i+1] if i+1<len(nodes) else 0)
  self.putq(self.ctx+8,1);self.putq(self.ctx+16,nodes[0] if nodes else 0)
  self.putq(self.ctx+24,len(nodes));self.putq(self.bucket,self.ctx+16 if nodes else 0)
 def insert(self,key):
  if key not in self.nodes:
   a=self.next;self.next+=0x100
   self.u.mem_write(a,bytes(240));self.putq(a+8,key);self.putq(a+16,key)
   self.nodes[key]=a;self.link()
  return self.nodes[key]
 def hook(self,u,pc,size,data):
  if pc==self.ret:u.emu_stop();return
  if pc==0x263a30:
   key=self.q(self.reg(1));u.reg_write(UC_ARM64_REG_X0,self.insert(key))
  elif pc==0x2637e8:
   key=self.q(self.reg(1));self.nodes.pop(key,None);self.link()
  elif pc==0x2ea56c:
   ptr=self.reg(0)
   self.nodes={k:v for k,v in self.nodes.items() if v!=ptr}
  elif pc==0x2efda0:
   a,n=self.reg(0),self.reg(2);u.mem_write(a,bytes([self.reg(1)&255])*n)
  elif pc==0x2f0150:
   x=U('f',P('I',u.reg_read(UC_ARM64_REG_S0)))[0]
   y=U('f',P('I',u.reg_read(UC_ARM64_REG_S1)))[0]
   u.reg_write(UC_ARM64_REG_S0,U('I',P('f',self.hypot(x,y)))[0])
  elif pc==0x2efd80:raise RuntimeError('original stack canary failed')
  else:return
  u.reg_write(UC_ARM64_REG_PC,u.reg_read(UC_ARM64_REG_LR))
 def run(self,c):
  self.ctx=0x2000000;self.bucket=0x2000100;self.next=0x2100000;self.nodes={}
  self.u.mem_write(self.ctx,bytes(0x200));self.putq(self.ctx,self.bucket)
  self.link()
  for key,v in c['cache'].items():
   a=self.insert(key);self.u.mem_write(a+24,v[:196]);self.u.mem_write(a+224,v[196:204]);self.u.mem_write(a+232,v[204:])
  base=0x2010000;blob=b''.join(c['entities']);self.u.mem_write(base,blob or bytes(216))
  self.u.mem_write(0x2000200,P('QQQ',base,base+len(blob),base+len(blob)))
  self.u.mem_write(0x2000300,P('fff',*c['selfpos']))
  args=[self.ctx,c['enabled'],0x2000200,c['self'],0x2000300,c['selfvalid'],c['now']&((1<<64)-1)]
  for i,x in enumerate(args):self.u.reg_write(UC_ARM64_REG_X0+i,x)
  self.u.reg_write(UC_ARM64_REG_SP,0x11ff000);self.u.reg_write(UC_ARM64_REG_LR,self.ret)
  self.u.emu_start(0x25fc4c,self.ret,count=1000000)
  if self.u.reg_read(UC_ARM64_REG_PC)!=self.ret:raise RuntimeError('instruction budget exhausted')
  entities=bytes(self.u.mem_read(base,len(blob)))
  cache={}
  for key,a in sorted(self.nodes.items()):
   cache[key]=bytes(self.u.mem_read(a+24,196))+bytes(self.u.mem_read(a+224,9))
  return entities,cache

def vec(pos):return P('fff',*pos)
def entity(key=100,position=(1000.,2000.,300.),bones=None,pv=1,bv=1,scalar=12,active=1):
 if bones is None:bones=[(position[0],position[1],position[2]+80.)]*15
 return P('QiB3xIBB2x',key,scalar,bool(scalar),active,pv,bv)+vec(position)+b''.join(map(vec,bones))
def entry(position=(1000.,2000.,300.),time=1000000000,init=1,scalar=12):
 return vec(position)+vec((0.,0.,80.))*15+P('iqB',scalar,time,init)
def case(label,entities=None,cache=None,**kw):
 return dict(label=label,entities=entities or [entity()],cache=cache or {},enabled=1,self=999,selfpos=(0.,0.,0.),selfvalid=0,now=1000000000,**kw) if not kw else dict(case(label,entities,cache),**kw)
def make_cases():
 cases=[case('first good frame'),case('empty',[])];cases[-1]['entities']=[]
 for age in [-1,0,1,10000000,119999999,120000000,120000001,121000000,1000000000,1000000001]:
  for init in [0,1,3]:
   for label,e in [('good',entity()),('missing pos',entity(pv=0)),('nan',entity(position=(NAN,0.,0.))),('bone absent',entity(bv=0)),('jump',entity(position=(5000.,2000.,300.))),('scalar fallback',entity(scalar=0))]:
    cases.append(case(f'{label}/age={age}/init={init}',[e],{100:entry(init=init)},now=1000000000+age))
 for enabled in [0,2,1,3]:cases.append(case(f'enabled={enabled}',cache={100:entry(),999:entry()},enabled=enabled))
 for dist in [0.,49.999,50.,50.001]:cases.append(case(f'near={dist}',selfpos=(1000.+dist,2000.,300.),selfvalid=1))
 cases += [case('erase self',[entity(999),entity(100)],{999:entry(),100:entry()}),case('fallback self',[entity(999),entity(100)],selfvalid=0),case('inactive',[entity(active=0)],{100:entry()}),case('zero id',[entity(0)])]
 for axis in range(3):
  for bad in [NAN,float('inf'),-float('inf'),-50000.,-50000.01,-90000.,-1000.,-1000.01]:
   pos=[0.,0.,0.];pos[axis]=bad;cases.append(case(f'pos-boundary/{axis}/{bad}',[entity(position=pos)]))
 for i in range(16):
  b=[(1000.,2000.,380.)]*15
  for k in range(i):b[k]=(NAN,NAN,NAN)
  cases.append(case(f'NaN bone count {i}',[entity(bones=b)]))
 rng=random.Random(0x25fc4c)
 for i in range(350):
  e=[];c={};now=rng.randrange(900000000,2300000000)
  for key in range(100,100+rng.randrange(1,5)):
   pos=[F(1000+rng.uniform(-200,200)),F(2000+rng.uniform(-200,200)),F(300+rng.uniform(-10,10))]
   bones=[tuple(F(p+d) for p,d in zip(pos,(rng.uniform(-80,80),rng.uniform(-80,80),rng.uniform(20,150)))) for _ in range(15)]
   if rng.random()<.2:pos[rng.randrange(3)]=NAN
   e.append(entity(key,pos,bones,rng.choice([0,1,1,1,3]),rng.choice([0,1,1,1,3]),rng.choice([0,0,12]),rng.choice([0,1,1])))
   if rng.random()<.8:c[key]=entry(time=rng.randrange(900000000,2100000000),init=rng.choice([0,1,1,1,3]))
  cases.append(case(f'random-{i}',e,c,now=now,self=100 if rng.random()<.1 else 999))
 return cases

def encode(cases):
 b=P('I',len(cases))
 for c in cases:
  b+=P('BBQfffqI',c['enabled'],c['selfvalid'],c['self'],*c['selfpos'],c['now'],len(c['entities']))+b''.join(c['entities'])+P('I',len(c['cache']))
  for k,v in c['cache'].items():b+=P('Q',k)+v
 return b
def decode(raw,cases):
 off=0;out=[]
 for _ in cases:
  n=U('I',raw[off:off+4])[0];off+=4;e=raw[off:off+n*216];off+=n*216
  n=U('I',raw[off:off+4])[0];off+=4;c={}
  for i in range(n):
   k=U('Q',raw[off:off+8])[0];off+=8;c[k]=raw[off:off+205];off+=205
  out.append((e,c))
 assert off==len(raw),(off,len(raw))
 return out

def main():
 ap=argparse.ArgumentParser();ap.add_argument('sample');ap.add_argument('--runner',required=True);ap.add_argument('--report');a=ap.parse_args()
 sha=hashlib.sha256(pathlib.Path(a.sample).read_bytes()).hexdigest()
 assert sha=='505f0048dd0dc52d4105dc952e353de8b9a0e7611242021694e9716ed4f4e784','unexpected sample'
 cases=make_cases();native=decode(subprocess.check_output([a.runner],input=encode(cases)),cases);o=Oracle(a.sample);failed=[]
 for i,c in enumerate(cases):
  actual=o.run(c);expected=native[i]
  if actual!=expected:
   failed.append(c['label'])
   print('FAIL',i,c['label'],'entities',actual[0]==expected[0],'cache',actual[1]==expected[1])
   for j,(x,y) in enumerate(zip(actual[0],expected[0])):
    if x!=y:print('first entity byte mismatch',j,hex(x),hex(y));break
   if len(failed)>=5:break
 report=dict(sample_sha256=sha,cases=len(cases),failed=failed,comparison='byte-exact entity records and all semantic cache fields',entry='0x25FC4C',substitutions=['libc hypotf','memset','STL node allocation/insertion/erase/deallocation'])
 print(json.dumps(report,indent=2))
 if a.report:pathlib.Path(a.report).write_text(json.dumps(report,indent=2)+'\n')
 return bool(failed)
if __name__=='__main__':sys.exit(main())
