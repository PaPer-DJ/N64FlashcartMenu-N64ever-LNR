"""Execute just the compiled MIPS digital input block, including delay slots."""
import struct,sys,subprocess
from pathlib import Path
root=Path(sys.argv[1])
def check_monitor(name):
    elf=str(root/(name+'.elf'))
    nm=subprocess.check_output(['mips64-elf-nm','-n',elf],text=True)
    symbols={s[2]:int(s[0],16) for line in nm.splitlines() if len(s:=line.split())==3}
    secs=subprocess.check_output(['mips64-elf-objdump','-h',elf],text=True)
    start=next(int(l.split()[3],16) for l in secs.splitlines() if ' .text ' in l)
    off=symbols['mt_digital']-start-12
    end=symbols['mt_digital_done']-start
    blob=(root/(name+'.bin')).read_bytes()[off:end]
    code=struct.unpack('>'+str(len(blob)//4)+'I',blob)
    assert code[0]==0x934a01bc and code[3]==0x90c50003
    for enabled in (0,1):
        for b in range(256):
            ram=bytearray(512)
            ram[444:448]=bytes([enabled,0,0,1])
            ram[0:8]=bytes([1,4,1,b,165,27,0xfb,0xfe])
            want=ram.copy()
            if enabled and b&15:
                x=(0,1,-1,0)[b&3]
                y=(0,-1,1,0)[(b>>2)&3]
                scale=56 if x and y else 80
                want[3]&=240
                want[5:7]=bytes([scale*x&255,scale*y&255])
            r=[0]+[0xCD00+i for i in range(1,32)]
            r[26]=r[6]=0
            keep=r[:]
            pc,delayed=0,None
            for _ in range(50):
                if pc==len(code):break
                w=code[pc];op=w>>26;rs=(w>>21)&31;rt=(w>>16)&31;rd=(w>>11)&31
                sh=(w>>6)&31;fn=w&63;imm=w&65535
                a=r[rs];t=r[rt]
                after,delayed=delayed,None
                if op==36:r[rt]=ram[a+imm]
                elif op==40:ram[a+imm]=t&255
                elif op==4:
                    if a==t:delayed=pc+1+imm
                elif op==12:r[rt]=a&imm
                elif op==0:
                    r[rd]={0:t<<sh,2:t>>sh,33:a+t,35:a-t,36:a&t}[fn]&0xffffffff
                else:raise ValueError(hex(w))
                r[0]=0
                pc=pc+1 if after is None else after
            assert pc==len(code) and ram==want,(b,enabled,pc,name)
            assert all(keep[i]==r[i] for i in range(32) if i not in (2,4,5,7,10))
    print(name,'ON/OFF, diagonals, opposite directions, raw combo, guards and delay slots OK.')
for name in ['monitor','monitor_hi','monitor64','monitor64b']:
    check_monitor(name)
