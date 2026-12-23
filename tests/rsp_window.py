"""Regression for libdragon #952 (5cb976a, pinned MIPS64 toolchain).
Exercise the linked RSP queue handler, not a console/timing or sound emulator.
Sweep the gap between the two VR4300 stores in highpri_begin, starting when
the RSP is following a patched jump across the preceding highpri epilogue.
Vector setup does not affect scalar flow. DMA is synchronous. A WRITE_WORD
marker replaces audio work, so we can detect a false return as well as a hang.
"""
from pathlib import Path
import struct, subprocess, re, sys

def tool(*args):
    return subprocess.check_output(['mips64-elf-'+args[0],*args[1:]],text=True)

def linked(elf):
    raw=Path(elf).read_bytes()
    addr={name:int(at,16) for at,name in re.findall(r'(?m)^([a-f0-9]+) . (rsp_queue_\w+)$',tool('nm',elf))}
    line=next(l for l in tool('objdump','-h',elf).splitlines() if ' .data ' in l)
    _,_,size,vma,_,offset,*_=line.split()
    def section(what):
        name='rsp_queue_'+what
        p=addr[name+'_start']-int(vma,16)+int(offset,16)
        return raw[p:p+addr[name+'_size']]
    text=section('text')
    assert len(text)==0x280 and len(section('data'))==0x1f8
    # Identify both straight-line tails by actual sw source register and immediate.
    listing=tool('objdump','--disassemble=rspq_highpri_begin',elf)
    regs={}; stores=[]
    for l in listing.splitlines():
        m=re.match(r'\s*[a-f0-9]+:\s+([a-f0-9]{8})\s+',l)
        if not m: continue
        w=int(m[1],16); op=w>>26; rs=(w>>21)&31; rt=(w>>16)&31; imm=w&65535
        if op==15: regs[rt]=imm<<16
        elif op==43:
            if regs.get(rt)==0x40000 and regs.get(rs)==0xa4040000 and imm==16: stores.append('signal')
            if regs.get(rt)==0x06030000 and imm==0: stores.append('enqueue')
        elif op in (9,13,35,55): regs.pop(rt,None)
        elif op==0: regs.pop((w>>11)&31,None)
    assert len(stores)==4 and stores[:2]==stores[2:],stores
    return struct.unpack('>160I',text),section('data'),stores[:2]

class Rsp:
    def __init__(self,img,pending):
        self.ins=img[0];self.mem=bytearray(4096);self.mem[:len(img[1])]=img[1]
        self.ram=bytearray(0x4000);self.reg=[0]*32;self.cop=[0]*8
        self.pc=0x144;self.jump=None;self.reg[4]=0x02001000
        self.status=0x1400|pending  # highpri running, high buffer done
        self.store(0x78,0x2000)    # lowpri return address
        self.store(0x7c,0x1000)
    def store(self,p,x):
        struct.pack_into('>I',self.mem,p,x)
    def load(self,p):
        return struct.unpack_from('>I',self.mem,p)[0]
    def flush(self):
        self.status=(self.status&~3)|0x4000
    def run(self,n):
        r=self.reg
        for _ in range(n):
            if self.status&1: return
            pc=self.pc; w=self.ins[pc>>2]; op=w>>26; fn=w&63
            s=(w>>21)&31;t=(w>>16)&31;d=(w>>11)&31;a=(w>>6)&31
            u=w&65535;i=u if u<32768 else u-65536
            p=(r[s]+i)&4095
            self.pc=self.jump if self.jump!=None else pc+4
            self.jump=None
            if op==0:
                if fn==13: self.status|=3
                elif fn==0: r[d]=r[t]<<a
                elif fn==2: r[d]=r[t]>>a
                elif fn==8:self.jump=r[s]&4095
                elif fn in (32,33):r[d]=r[s]+r[t]
                elif fn==34:r[d]=r[s]-r[t]
                elif fn==36:r[d]=r[s]&r[t]
                elif fn==37:r[d]=r[s]|r[t]
                elif fn==42:r[d]=int(r[s]<r[t]) # bounded non-negative lengths
                else:raise ValueError((pc,hex(w)))
                r[d]&=0xffffffff
            elif op in (2,3):
                if op==3:r[31]=pc+8
                self.jump=w*4&4095
            elif op in (1,4,5):
                if op==1:assert t==1
                if (r[s]<0x80000000 if op==1 else (r[s]==r[t])==(op==4)): self.jump=pc+4+4*i
            elif op in (8,9):r[t]=(r[s]+i)&0xffffffff
            elif op==12:r[t]=r[s]&u
            elif op==15:r[t]=u<<16
            elif op==35:r[t]=self.load(p)
            elif op==37:r[t]=struct.unpack_from('>H',self.mem,p)[0]
            elif op==43:self.store(p,r[t])
            elif op==16:
                if s==0:
                    assert d in (4,5)
                    r[t]=self.status if d==4 else 0
                elif s==4:
                    self.cop[d]=r[t]
                    if d==4:
                        for k in range(8):
                            if r[t]&(1<<(9+2*k)):self.status&=~(128<<k)
                            if r[t]&(1<<(10+2*k)):self.status|=128<<k
                    elif d==2:
                        off=self.cop[1]&0xfffff8; dst=self.cop[0]&4095
                        assert dst==160 and (r[t]&4095)==255
                        self.mem[dst:dst+256]=self.ram[off:off+256]
                    else:assert d in (0,1)
                else:raise ValueError((pc,hex(w)))
            elif w not in (0x4bffff84,0x4a00002c):raise ValueError((pc,hex(w)))
            r[0]=0

def test(img):
    failures=set(); n=0
    for extra in (0,0x2000):
        for delay in range(0,193):
            rsp=Rsp(img,extra)
            for act in img[2]:
                if act=='signal':rsp.status|=0x800
                else:struct.pack_into('>I',rsp.ram,0x1000,0x06030000)
                if act==img[2][0]:rsp.run(delay)
            # Marker + status NOP (8-byte aligned next slot) + epilogue; the queue's JUMP and SWAP_BUFFERS are real.
            struct.pack_into('>7I',rsp.ram,0x1004,0x01000080,0xa5a51234,0x06000000,0x02001014,0x07000020,0x24,0x8000)
            rsp.flush();rsp.run(10);rsp.flush();rsp.run(2000)
            assert rsp.pc==0x18 and rsp.status&3==3 and rsp.load(0x80)==0xa5a51234
            if rsp.status&0xc00:
                assert rsp.reg[28]==0 and rsp.load(0x1dc)==rsp.load(0x7c)
                failures.add((rsp.pc,rsp.status));n+=1
            else:assert rsp.load(0x1dc)&0xFFFFFF==0x2000
    print(' -> '.join(img[2]),'blocked windows',n,'/ 386',*[f'PC={pc:03X} STATUS={st:04X}' for pc,st in sorted(failures)])
    return failures

if __name__=='__main__':
    for name in (a for a in sys.argv[1:] if a!='--baseline'):
        img=linked(name)
        old='--baseline' in sys.argv and name==sys.argv[1]
        if old: assert test(img)=={(0x18,0x1403),(0x18,0x3403)}
        else: assert not test(img)
