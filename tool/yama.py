"""Ust ekrandaki gostergeleri gizleyen yukleme yamasi (load-plan.json) uretir.
Posta kutusu: +0 geri sayim (modul 30 yazar, oyun her karede 1 azaltir), +4 gizlenecekler maskesi.
Geri sayim bitince (alt ekran kapali/modul durdu) oyun her seyi yine kendi cizer."""
import json,struct,subprocess,tempfile,sys
from pathlib import Path
B='66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24
IMG=Path('dump/update/main.img').read_bytes()
AT=0x532440; END=0x533000 # metin bolumunun sonundaki bos alan
NDK=next(Path('ndk-indir').glob('*/toolchains/llvm/prebuilt/*/bin'))
# (adres, maske biti (16+: deneme maskesi, +8), gizliyken: None = islevden don, sayi = o adrese atla,
# 'sus' = islev calisir ama cizimleri yutulur: menulerin animasyonu cizim islevinde ilerliyor)
GIZLE=[(0xd3070,0,None),(0xd3570,0,None),(0xd3760,0,None),(0x1e7484,1,0x1e7714),
 # zindan haritasi: cerceve; maske, parcalar, oyuncu, merdiven, dusman, sandik
 (0x2bba10,2,0x2bba24),*((a,2,None) for a in (0x2c0460,0x2bde00,0x2c07b0,0x2c0b50,0x2c0ee0,0x2c1470)),
 # savas: komut cemberi ve listeler; diyalog secenekleri
 (0x8afa0,3,'sus'),(0x8b380,3,'sus'),(0x2dcabc,4,0x2dcac0), # donus 1: acilis bitti, imleci oyun yerlestirsin
 (0x206970,4,0x2077fc),(0x20a6c0,4,0x20ac18),(0x2084b8,4,0x208424), # secim kutusu, uc pencere stili
 # acilis/kapanis animasyonu cizilmez, hemen bitmis sayilir (ucuncu stilde zaten yok)
 (0x206768,4,0x2068ec),(0x206b44,4,0x206d78),(0x20a450,4,0x20a694),(0x20a904,4,0x20a224)]
if Path('tool/yama_ek.json').exists(): GIZLE+=[tuple(x) for x in json.loads(Path('tool/yama_ek.json').read_text())]
KARE=0x2ddec0; CIZ=(0x527ea4,0x527ef4) # nvn DrawArrays / DrawElementsBaseVertex sarmalayicilari
w=lambda a: struct.unpack_from('<I',IMG,a)[0]
def ilk(a,geri):
    """Yamalanan ilk komutu yeni yerinde ayni isi yapacak bicimde yazar."""
    i=w(a)
    if i>>26==0x25: # bl
        o=(i&0x3ffffff); o-=(o>>25)<<26; return f'bl {a+o*4:#x}-{AT:#x}+taban'
    assert i>>24&0x1f not in(0x10,) and i>>26 not in(5,) and i&0x7c000000 not in(0x34000000,), hex(a) # adrp/b/cbz tasinamaz
    return f'.inst {i:#x}'
S=['.text','taban:','k0:']; K=[(KARE,'k0')]
kutu='adrp x16, taban\n add x16, x16, #0'
S+=[kutu,'ldr w17,[x16]','cbz w17,1f','sub w17,w17,#1','str w17,[x16]','1:',ilk(KARE,0),f'b {KARE+4:#x}-{AT:#x}+taban']
for a in CIZ: S+=[f'c{a:x}:',kutu,'ldr w17,[x16,#12]','cbz w17,1f','ret','1:',ilk(a,0),f'b {a+4:#x}-{AT:#x}+taban']; K.append((a,f'c{a:x}'))
SUS=f'stp x29,x30,[sp,#-16]!\n mov w17,#1\n str w17,[x16,#12]\n bl 1f\n {kutu}\n str wzr,[x16,#12]\n ldp x29,x30,[sp],#16\n ret'
for n,(a,bit,git) in enumerate(GIZLE,1):
    S+=[f'k{n}:',kutu,'ldr w17,[x16]','cbz w17,1f',f'ldr w17,[x16,#{4 if bit<16 else 8}]',f'tbz w17,#{bit},1f','mov x0,xzr\n ret' if git is None else SUS if git=='sus' else f'mov x0,#1\n b {git:#x}-{AT:#x}+taban','1:',ilk(a,0),f'b {a+4:#x}-{AT:#x}+taban']; K.append((a,f'k{n}'))
with tempfile.TemporaryDirectory() as t:
    t=Path(t); (t/'y.s').write_text('\n'.join(S)+'\n')
    subprocess.run([NDK/'clang','--target=aarch64-linux-gnu','-c',t/'y.s','-o',t/'y.o'],check=True)
    sym={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([NDK/'llvm-nm',t/'y.o'],text=True).split('\n') if l}
    # taban'i AT adresine bagla ki goreli atlamalar dogru cozulsun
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
O=Path(f'eden-duo-companions/packages/Persona4Golden/dualscreen/guest/{B}/load-plan.json'); O.parent.mkdir(parents=True,exist_ok=True); O.write_text(json.dumps(P,indent=1)+'\n'); print('yama',len(kod),'bayt',len(K),'kanca')
