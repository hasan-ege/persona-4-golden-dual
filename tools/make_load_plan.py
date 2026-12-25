"""Writes load-plan.json, the hooks that keep the top screen from drawing what the bottom screen shows.
Needs the game's decompressed main at dump/update/main.img and the Android NDK in $NDK.
Mailbox: +0 countdown (the module writes 30, the game takes 1 off each frame), +4 what to hide,
+8 the same for experiments, +12 set while a function runs with its draws swallowed.
Once the countdown ends (no second screen, module stopped) the game draws everything itself again."""
import json,os,struct,subprocess,tempfile,sys
from pathlib import Path
B='66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24
IMG=Path('dump/update/main.img').read_bytes()
AT=0x532440; END=0x533000 # free space at the end of the text segment
NDK=next(Path(os.environ['NDK']).glob('toolchains/llvm/prebuilt/*/bin'))
# (address, mask bit (16+: the experiment mask), while hidden: None = return, a number = jump there,
# 'mute' = the function runs but its draws are swallowed: menus advance their animation while drawing)
HIDE=[(0xd3070,0,None),(0xd3570,0,None),(0xd3760,0,None),(0x1e7484,1,0x1e7714),
 # dungeon map: frame; mask, pieces, player, stairs, enemy, chest
 (0x2bba10,2,0x2bba24),*((a,2,None) for a in (0x2c0460,0x2bde00,0x2c07b0,0x2c0b50,0x2c0ee0,0x2c1470)),
 # battle: command ring and lists; conversation choices
 (0x8afa0,3,'mute'),(0x8b380,3,'mute'),(0x2dcabc,4,0x2dcac0), # returns 1, opening done, so the game places its cursor
 (0x206970,4,0x2077fc),(0x20a6c0,4,0x20ac18),(0x2084b8,4,0x208424), # choice box, three window styles
 # opening and closing animations are not drawn and end at once (the third style has none)
 (0x206768,4,0x2068ec),(0x206b44,4,0x206d78),(0x20a450,4,0x20a694),(0x20a904,4,0x20a224)]
FRAME=0x2ddec0; DRAWS=(0x527ea4,0x527ef4) # the wrappers of nvn DrawArrays / DrawElementsBaseVertex
w=lambda a: struct.unpack_from('<I',IMG,a)[0]
def first(a):
    """The replaced first instruction, written to do the same from its new place."""
    i=w(a)
    if i>>26==0x25: # bl
        o=(i&0x3ffffff); o-=(o>>25)<<26; return f'bl {a+o*4:#x}-{AT:#x}+base'
    assert i>>24&0x1f not in(0x10,) and i>>26 not in(5,) and i&0x7c000000 not in(0x34000000,), hex(a) # adrp/b/cbz cannot be moved
    return f'.inst {i:#x}'
S=['.text','base:','k0:']; K=[(FRAME,'k0')]
box='adrp x16, base\n add x16, x16, #0'
S+=[box,'ldr w17,[x16]','cbz w17,1f','sub w17,w17,#1','str w17,[x16]','1:',first(FRAME),f'b {FRAME+4:#x}-{AT:#x}+base']
for a in DRAWS: S+=[f'c{a:x}:',box,'ldr w17,[x16,#12]','cbz w17,1f','ret','1:',first(a),f'b {a+4:#x}-{AT:#x}+base']; K.append((a,f'c{a:x}'))
MUTE=f'stp x29,x30,[sp,#-16]!\n mov w17,#1\n str w17,[x16,#12]\n bl 1f\n {box}\n str wzr,[x16,#12]\n ldp x29,x30,[sp],#16\n ret'
for n,(a,bit,to) in enumerate(HIDE,1):
    S+=[f'k{n}:',box,'ldr w17,[x16]','cbz w17,1f',f'ldr w17,[x16,#{4 if bit<16 else 8}]',f'tbz w17,#{bit},1f','mov x0,xzr\n ret' if to is None else MUTE if to=='mute' else f'mov x0,#1\n b {to:#x}-{AT:#x}+base','1:',first(a),f'b {a+4:#x}-{AT:#x}+base']; K.append((a,f'k{n}'))
with tempfile.TemporaryDirectory() as t:
    t=Path(t); (t/'y.s').write_text('\n'.join(S)+'\n')
    subprocess.run([NDK/'clang','--target=aarch64-linux-gnu','-c',t/'y.s','-o',t/'y.o'],check=True)
    sym={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([NDK/'llvm-nm',t/'y.o'],text=True).split('\n') if l}
    # link the base at AT so that relative branches resolve
    subprocess.run([NDK/'ld.lld','-Ttext',hex(AT),'--entry',hex(AT),'-o',t/'y.elf',t/'y.o'],check=True)
    subprocess.run([NDK/'llvm-objcopy','-O','binary','-j','.text',t/'y.elf',t/'y.bin'],check=True); code=(t/'y.bin').read_bytes()
    if '-v' in sys.argv: print(subprocess.check_output([NDK/'llvm-objdump','-d',t/'y.elf'],text=True))
assert AT+len(code)<=END and not any(IMG[AT:AT+len(code)])
rel=[]
for o in range(0,len(code),4):
    i=struct.unpack_from('<I',code,o)[0]
    if i&0x9f00001f==0x90000010: # adrp x16
        rel+=[{'offset':o,'kind':'aarch64_adrp','target':'mailbox','addend':0},{'offset':o+4,'kind':'aarch64_add_lo12','target':'mailbox','addend':0}]
        code=code[:o]+struct.pack('<I',0x90000010)+code[o+4:]
def branch(a,h): return struct.pack('<I',0x14000000|((h-a)>>2&0x3ffffff)).hex()
P={'format':1,'title_id':'010062B01525C000','build_id':B,'module':'main',
 'layout':{'segments':[{'location':0,'size':0x532430},{'location':0x533000,'size':0x1c8be8},{'location':0x6fc000,'size':0x188440}],'bss_size':0x1d700bc0},
 'mailbox_size':4096,
 'patches':[{'offset':a,'expected':IMG[a:a+4].hex(),'replacement':branch(a,AT+sym[k])} for a,k in K],
 'payloads':[{'offset':AT,'expected':'00'*len(code),'bytes':code.hex(),'relocations':rel}]}
O=Path(f'overlay/packages/Persona4Golden/dualscreen/guest/{B}/load-plan.json'); O.parent.mkdir(parents=True,exist_ok=True); O.write_text(json.dumps(P,indent=1)+'\n'); print('load plan:',len(code),'bytes,',len(K),'hooks')
