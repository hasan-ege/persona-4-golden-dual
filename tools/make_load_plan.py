"""Writes the load plan that stops the top screen from drawing what the bottom screen shows.
Mailbox: +0 countdown (the module writes 30, the game takes 1 off every frame), +4 mask of what to hide, +16 rows per column.
When the countdown runs out (no bottom screen, module stopped) the game draws everything itself again."""
import os,json,struct,subprocess,tempfile,sys
from pathlib import Path
B='66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24
IMG=Path('dump/update/main.img').read_bytes()
AT=0x532440; END=0x533000 # the free space at the end of the code
NDK=next(Path(os.environ['NDK']).glob('toolchains/llvm/prebuilt/*/bin'))
# (address, mask bit, while hidden: None = return, number = jump there,
# 'sus' = the function runs but its draws are swallowed: menus animate inside their draw function;
# 'ac' ... 'kapa': only what the function draws in between is; 'kapa' runs even if the hiding ended meanwhile)
GIZLE=[(0xd3070,0,None),(0xd3570,0,None),(0xd3760,0,None),(0x1e7484,1,0x1e7714),
 # dungeon map: frame; mask, pieces, player, stairs, enemy, chest
 (0x2bba10,2,0x2bba24),*((a,2,None) for a in (0x2c0460,0x2bde00,0x2c07b0,0x2c0b50,0x2c0ee0,0x2c1470)),
 (0x1d5844,2,0x1d585c), # map button: do not open the hidden large map, which pauses the game
 # battle: command ring and lists; conversation choices
 (0x8afa0,3,'sus'),(0x8b380,3,'sus'),(0x2dcabc,4,0x2dcac0), # returns 1: opened, the game places the cursor
 (0x206970,4,0x2077fc),(0x20a6c0,4,0x20ac18),(0x2084b8,4,0x208424), # choice box, three window styles
 # its opening and closing count as finished at once
 (0x206768,4,0x2068ec),(0x206b44,4,0x206d78),(0x20a450,4,0x20a694),(0x20a904,4,0x20a224),
 *((a,7,'sus') for a in (0x207ac0,0x207c50,0x20cba0,0x2dc9b0)), # message window: two frames, opening pieces, text; the portrait
 (0x2c43bc,7,0x2c46f8), # the blink timer keeps running
 *((a,7,a+4) for a in (0x205ca4,0x205cd4,0x206e90,0x206ec0,0x207104,0x207134)), # the ring that waits for a press: closing, waiting, pressed
 (0x26ef10,5,None),(0x104bcc,6,0x104cd8), # title menu entries (logo and stars stay), pause menu entries
 *((a,8,'sus') for a in (0x18beb0,0x1b2900,0x14df40,0x17c540,0x17cc50,0x1926d0,0x1a3e40,0x175830)), # shops: medicine, weapons, books; the money panel; produce, trades, clothes
 (0x27a5a0,9,'ac'),(0x27b964,9,'kapa'), # the list of saved games; its yellow backdrop stays
 (0x1dbee8,10,0x1dbec8),(0x1dc11c,10,0x1dc0fc),(0x17f470,11,None),(0x160850,11,'ac'),(0x160d3c,11,'kapa'),(0x161058,11,'ac'),(0x161548,11,'kapa'),(0x10fb28,12,0x110a10),
 *((a,13,'ac') for a in (0x102f40,0x103358,0x103ac4)),(0x103cb0,13,'kapa')] # the quests' header, list and text; the places on the map of the town; the lines of the Velvet Room's menus
KARE=0x2ddec0; CIZ=(0x527ea4,0x527ef4) # nvn DrawArrays / DrawElementsBaseVertex wrappers
w=lambda a: struct.unpack_from('<I',IMG,a)[0]
def ilk(a,geri):
    """The replaced instruction, written so that it does the same at its new place."""
    i=w(a)
    if i>>26==0x25: # bl
        o=(i&0x3ffffff); o-=(o>>25)<<26; return f'bl {a+o*4:#x}-{AT:#x}+taban'
    assert i>>24&0x1f not in(0x10,) and i>>26 not in(5,) and i&0x7c000000 not in(0x34000000,), hex(a) # adrp/b/cbz cannot be moved
    return f'.inst {i:#x}'
S=['.text','taban:','k0:']; K=[(KARE,'k0')]
kutu='adrp x16, taban\n add x16, x16, #0'
S+=[kutu,'ldr w17,[x16]','cbz w17,1f','sub w17,w17,#1','str w17,[x16]','1:',ilk(KARE,0),f'b {KARE+4:#x}-{AT:#x}+taban']
for a in CIZ: S+=[f'c{a:x}:',kutu,'ldr w17,[x16,#12]','cbz w17,1f','ret','1:',ilk(a,0),f'b {a+4:#x}-{AT:#x}+taban']; K.append((a,f'c{a:x}'))
SUS=f'stp x29,x30,[sp,#-16]!\n mov w17,#1\n str w17,[x16,#12]\n bl 1f\n {kutu}\n str wzr,[x16,#12]\n ldp x29,x30,[sp],#16\n ret'
for n,(a,bit,git) in enumerate(GIZLE,1):
    S+=[f'k{n}:',kutu,*(['str wzr,[x16,#12]'] if git=='kapa' else []),'ldr w17,[x16]','cbz w17,1f',f'ldr w17,[x16,#{4 if bit<16 else 8}]',f'tbz w17,#{bit},1f','mov x0,xzr\n ret' if git is None else SUS if git=='sus' else 'mov w17,#1\n str w17,[x16,#12]' if git=='ac' else '' if git=='kapa' else f'mov x0,#1\n b {git:#x}-{AT:#x}+taban','1:',ilk(a,0),f'b {a+4:#x}-{AT:#x}+taban']; K.append((a,f'k{n}'))
# left/right skip a page in the game; down here there are columns, so go to the next column in the same row
for a in (0x9a67c,): # x19 = list (+2 top row, +4 cursor, +6 visible, +8 count), x20 = buttons (+0xf0 pressed, +0xf8 held/repeat), 0xa0 = left|right
    S+=[f's{a:x}:',kutu,'ldr w17,[x16]','cbz w17,1f','ldr w17,[x16,#16]','cbz w17,1f',
        'ldr w12,[x20,#0xf8]','mov w21,#0xa0','ands w21,w12,w21','b.eq 1f','ldrh w9,[x19,#4]','mov w11,w9','ldr w12,[x20,#0xf0]','tst w12,w21','b.eq 2f', # holding must not bounce
        'ldrsh w12,[x19,#8]','cmp w12,w17','b.le 2f','subs w11,w9,w17','b.ge 3f','add w11,w9,w17','sub w14,w12,#1','cmp w11,w14','csel w11,w11,w14,lt',
        '3: strh w11,[x19,#4]','ldrh w13,[x19,#2]','cmp w13,w11','csel w13,w11,w13,hi','ldrsh w14,[x19,#6]','sub w14,w11,w14','add w14,w14,#1','cmp w14,w13','csel w13,w14,w13,gt','strh w13,[x19,#2]',
        f'2: b {0x9a730-AT:#x}+taban','1:',ilk(a,0),f'b {a+4-AT:#x}+taban']; K.append((a,f's{a:x}'))
with tempfile.TemporaryDirectory() as t:
    t=Path(t); (t/'y.s').write_text('\n'.join(S)+'\n')
    subprocess.run([NDK/'clang','--target=aarch64-linux-gnu','-c',t/'y.s','-o',t/'y.o'],check=True)
    sym={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([NDK/'llvm-nm',t/'y.o'],text=True).split('\n') if l}
    # link the base at AT so that relative branches resolve
    subprocess.run([NDK/'ld.lld','-Ttext',hex(AT),'--entry',hex(AT),'-o',t/'y.elf',t/'y.o'],check=True)
    subprocess.run([NDK/'llvm-objcopy','-O','binary','-j','.text',t/'y.elf',t/'y.bin'],check=True); kod=(t/'y.bin').read_bytes()
    if '-v' in sys.argv: print(subprocess.check_output([NDK/'llvm-objdump','-d',t/'y.elf'],text=True))
assert AT+len(kod)<=END and not any(IMG[AT:AT+len(kod)])
rel=[]
for o in range(0,len(kod),4):
    i=struct.unpack_from('<I',kod,o)[0]
    if i&0x9f00001f==0x90000010: # adrp x16
        rel+=[{'offset':o,'kind':'aarch64_adrp','target':'mailbox','addend':0},{'offset':o+4,'kind':'aarch64_add_lo12','target':'mailbox','addend':0}]
        kod=kod[:o]+struct.pack('<I',0x90000010)+kod[o+4:]
def dal(a,h): return struct.pack('<I',0x14000000|((h-a)>>2&0x3ffffff)).hex()
P={'format':1,'title_id':'010062B01525C000','build_id':B,'module':'main',
 'layout':{'segments':[{'location':0,'size':0x532430},{'location':0x533000,'size':0x1c8be8},{'location':0x6fc000,'size':0x188440}],'bss_size':0x1d700bc0},
 'mailbox_size':4096,
 'patches':[{'offset':a,'expected':IMG[a:a+4].hex(),'replacement':dal(a,AT+sym[k])} for a,k in K],
 'payloads':[{'offset':AT,'expected':'00'*len(kod),'bytes':kod.hex(),'relocations':rel}]}
O=Path(f'overlay/packages/Persona4Golden/dualscreen/guest/{B}/load-plan.json'); O.parent.mkdir(parents=True,exist_ok=True); O.write_text(json.dumps(P,indent=1)+'\n'); print('load plan:',len(kod),'bytes,',len(K),'hooks')
