"""Writes the companion's manifest (1240x1080). Art and font are read from the game at runtime, never shipped."""
import json,re
G='overlay/packages/Persona4Golden/dualscreen/'
Y,K,B='#FFFFD800','#FF1A1A1A','#FFFFFFFF'
OR,GR,RED,DIM='#FFFF9628','#FF5ADC78','#FFFF5A3C','#FF8C8C8C'
FILL='module:p4g:fill'
def spr(x,y,w,h,ids,c=None,a='l',**k): return {'type':'image','rect':[x,y,w,h],'src':f'module:p4g:row/{w}x{h}/{a}/{ids}','tint':c or B,**k}
def pic(x,y,w,h,b,c=None,**k): return {'type':'image','rect':[x,y,w,h],'src_bind':b,'tint':c or B,**k}
def tv(x,y): return [{'type':'image','rect':[x,y,640,640],'src':'module:p4g:tv','tint':B},pic(x+60,y+195,410,300,'static')] # only its screen is painted all the time
def lab(x,y,h,s,c=B,w=0,**k):
    k={'text':'',**k}
    if w: k={'fit_text':True,'wrap_width':w,'text_min_scale':3,'max_lines':1,**k}
    return {'type':'label','rect':[x,y,w,h],'text_scale':s,'color':c,'text_center_h':h,**k}
def box(x,y,w,h,c,**k): return {'type':'image','rect':[x,y,w,h],'src':FILL,'tint':c,**k} if c!='#00000000' or 'tint_bind' in k else {'type':'rect','rect':[x,y,w,h],'color':c,**k} # a touch area is an empty rect: in a repeated row an 'image' without a picture shows another widget's
def card(x,y,w,h,c,**k): return {'type':'image','rect':[x-12,y-12,w+24,h+24],'src':f'module:p4g:card/{w}x{h}','tint':c,**k}
KH='#FF6E3C00'
DK,SY='#FF2E2A26','#FF0F0F0E' # the game's own dark: a warm black, not grey
def bant(x,y,w,h,n,**k):
    """A row of the game's battle lists: black; the chosen one a yellow band with a streak of light and a red line at its foot"""
    return [box(x,y,w,h,SY,need_bind=n+'.on',**k),box(x,y+h-3,w,3,'#FF5C5010',need_bind=n+'.on',**k),box(x,y,w,h,'#FFFFFF1A',need_bind=n+'.sel',**k),box(x,y+h*5//8,w,3,'#FFFFFFC0',need_bind=n+'.sel',**k),box(x,y+h-6,w,6,'#FFFF5A0C',need_bind=n+'.sel',**k)]
# the filled parts of the full-page overlays: empty parts are not drawn, plain black ones are copied row by row
PARCA={
 'home':[(0, 440, 1240, 230), (0, 70, 780, 180), (620, 0, 230, 70), (0, 250, 810, 30), (810, 250, 70, 70), (880, 250, 360, 120), (0, 410, 620, 30), (620, 400, 410, 30), (1030, 390, 210, 40), (620, 430, 620, 10), (780, 70, 120, 180), (900, 130, 60, 120), (960, 170, 280, 80), (0, 970, 1240, 90), (620, 740, 620, 120), (0, 670, 680, 10), (0, 680, 270, 50), (270, 680, 410, 40), (680, 670, 560, 40), (570, 860, 670, 30), (0, 960, 1240, 10), (550, 740, 70, 120), (0, 1060, 1240, 20)],
 'page':[(0, 150, 1240, 780), (0, 120, 620, 30), (620, 110, 410, 30), (1030, 100, 210, 40), (620, 140, 620, 10), (0, 970, 1240, 90), (0, 930, 1240, 40), (0, 1060, 1240, 20)],
 'battle':[(0, 220, 1240, 320), (610, 200, 630, 20), (0, 190, 410, 10), (410, 180, 410, 20), (820, 170, 420, 30), (0, 200, 610, 20), (0, 540, 620, 20), (0, 560, 60, 50), (60, 560, 410, 40), (470, 560, 420, 30), (890, 560, 350, 20), (620, 540, 620, 20)],
 'orders':[(0, 660, 1240, 420), (620, 640, 620, 20), (0, 630, 410, 10), (410, 620, 410, 20), (820, 610, 420, 30), (0, 640, 620, 20)],
 'load':[(0, 890, 1240, 190), (620, 870, 620, 20), (400, 530, 440, 10), (240, 540, 760, 80), (360, 620, 520, 20), (0, 830, 450, 40), (450, 820, 410, 50), (860, 810, 380, 60), (0, 870, 620, 20)],
 'idle':[(240, 750, 140, 80), (380, 740, 140, 100), (520, 730, 200, 120), (720, 740, 140, 100), (860, 750, 140, 80)],
}
def fg(n,**k): return [{'type':'image','rect':[x,y,w,h],'src':'module:p4g:fg/'+n,'src_rect':[(x+.25)/1240,(y+.25)/1080,(x+w+.5)/1240,(y+h+.5)/1080],'tint':B,**k} for x,y,w,h in PARCA[n]]
# seridin ust katmanin arkasinda kalmayan yerleri; ekolayzirle ayni dikdortgene dusmesin diye onun ustunde bolunur
ACIK={'home':[(0,427),(678,965),(1065,1080)],'page':[(0,129),(930,965),(1065,1080)]}
def bg(n): return {'type':'image','rect':[0,0,1240,1080],'src':f'module:p4g:bg/{n}','tint':B}
def zemin(on,taban,serit=None,kapak=None):
    """The game menu's backdrop: yellow gradient, swaying coloured stripes, an equaliser standing on 'taban'; 'on' = shaded black areas on top."""
    W=[bg('menu')]
    # sagi solu yari saydam, ortasi dolu: orta parca kopyalanir
    S=[] if serit is None else [{'type':'image','rect':[serit+x,y,w,z-y],'src_bind':'lines','src_rect':[(x+.25)/257,0,(x+w+.5)/257,1],'tint':B,'x_bind':'sway'} for y,z in ACIK.get(on,[(0,790),(790,1080)]) for x,w in((0,20),(20,235),(255,2))]
    # sutunlar blok blok: tabanin arkasina inen blok cizilmez, savasta alt sutunlar komutlarin arkasindayken hicbiri; duraklatma menusunde duran seridin arkasindakiler de
    E=[{'type':'image','rect':[i*104-2,t-259+37*k,100,33],'src':f'module:p4g:eq/{min(k,1)}','tint':B,'y_bind':f'eq.{i}','need_bind':f'eq.{i}.{k}',**({'hide_bind':'eq.behind','hide_eq':1} if on=='battle' and t==1080 else {'hide_bind':'camp.still','hide_eq':1} if on is serit is None and 0<i<6 else {})} for t in taban for i in range(12) for k in range(7)]
    W+=E+[box(0,kapak,1240,1080-kapak,'#FFFFF424')]+S if kapak else S+E # kapak: where the columns come out from behind
    return W+(fg(on) if on else [])
def nav(on):
    W=[]
    for i,t in enumerate(('Today','Weather','Persona')):
        x=i*413
        if i==on: W+=[box(x+60,1048,293,6,Y)]
        W+=[lab(x+206,970,80,7,Y if i==on else B,text=t,align='center'),box(x,965,413,100,'#00000000',on_tap=f'page.{i+1}')]
    return W
def icons(x,y,i,c=B,**k): return {'type':'image','rect':[x,y,56,56],'src_bind':i,'tint':c,**k}
def iki(n,f): return [*f(B,dict(need_bind=n+'.on',hide_bind=n+'.sel',hide_eq=1)),*f(K,dict(need_bind=n+'.sel'))] # the chosen row: black on yellow
def press(x,y,w,h,t,on,act): return [card(x,y,w,h,DK,need_bind=on),lab(x+w//2,y-5,h,6,Y,text=t,align='center',need_bind=on),box(x-20,y-16,w+40,h+28,'#00000000',need_bind=on,on_tap=act)]
home=[*zemin('home',[965],590,1065),pic(60,105,580,110,'date'),pic(670,152,150,64,'wday',Y),pic(70,268,420,120,'slot'),
 spr(985,60,190,190,'259',a='c'),pic(1005,80,150,150,'weather'),lab(1080,268,56,7,K,bind_text='weather.name',align='center'),
 spr(50,535,110,60,'305',Y),pic(175,526,150,76,'lv'),
 spr(365,532,120,62,'301',OR),pic(500,526,290,76,'hp'),
 spr(810,532,115,62,'302',GR),pic(935,526,280,76,'sp'),
 card(-14,866,654,84,DK,need_bind='place.on'),lab(320,866,84,7,B,590,bind_text='place',need_bind='place.on',align='center'),
 spr(600,750,70,80,'1'),pic(690,765,500,70,'money'),*nav(0)]
DAY='forecast'
rep=dict(repeat=14,repeat_dy=108,scroll=DAY)
fc=[*zemin('page',[150],930),lab(60,30,80,9,K,text='Weather forecast'),
 lab(690,170,40,5,Y,text='Morning',align='center'),lab(1000,170,40,5,Y,text='Rest of the day',align='center'),
 {**pic(70,254,190,44,'day.{i}.date'),**rep},
 {**pic(280,256,100,40,'day.{i}.wday',B,hide_bind='day.{i}.sunday',hide_eq=1),**rep},
 {**pic(280,256,100,40,'day.{i}.wday',RED),'need_bind':'day.{i}.sunday',**rep}]
for x,p in((560,'am'),(870,'pm')):
    fc+=[{**pic(x,234,84,84,'day.{i}.'+p),**rep},{**lab(x+100,248,56,6,B,bind_text='day.{i}.'+p+'.name'),**rep}]
fc+=[{**box(60,330,1120,2,'#40FFFFFF',need_bind='day.{i}.on'),**rep},*nav(1)]
AFF=(67,68,69,70,71,73,74); STAT=('St','Ma','En','Ag','Lu')
per=[*zemin('page',[150],930),lab(60,30,80,9,K,text='Persona')]
rp=dict(repeat=12,repeat_dy=64)
r8=dict(repeat=8,repeat_dy=92) # up to eight: rows a finger can hit
per+=[{**box(26,188,408,84,Y,need_bind='pev.{i}.picked'),**r8},{**box(26,269,408,3,'#FF5C5010',need_bind='pev.{i}.on',hide_bind='pev.{i}.picked',hide_eq=1),**r8},{**box(26,188,10,84,OR,need_bind='pev.{i}.used'),**r8}]
for c1,c2,g in((K,K,dict(need_bind='pev.{i}.picked')),(B,Y,dict(need_bind='pev.{i}.on',hide_bind='pev.{i}.picked',hide_eq=1))): per+=[{**lab(50,184,84,7,c1,250,bind_text='pev.{i}.name',**g),**r8},{**lab(426,184,84,5,c2,bind_text='pev.{i}.lv',align='right',**g),**r8}]
per+=[{**box(26,184,408,92,'#00000000',on_tap='persona',payload='{i}',need_bind='pev.{i}.on'),**r8}]
per+=[{**card(40,190,390,58,Y,need_bind='per.{i}.picked'),**rp},
 {**lab(58,190,58,6,K,262,bind_text='per.{i}.name',need_bind='per.{i}.picked'),**rp},
 {**lab(58,190,58,6,B,262,bind_text='per.{i}.name',need_bind='per.{i}.on',hide_bind='per.{i}.picked',hide_eq=1),**rp},
 {**lab(418,190,58,5,K,bind_text='per.{i}.lv',need_bind='per.{i}.picked',align='right'),**rp},
 {**lab(418,190,58,5,DIM,bind_text='per.{i}.lv',need_bind='per.{i}.on',hide_bind='per.{i}.picked',hide_eq=1,align='right'),**rp},
 {**box(26,190,8,58,OR,need_bind='per.{i}.used'),**rp},
 {**box(40,188,390,62,'#00000000',on_tap='persona',payload='{i}',need_bind='per.{i}.on'),**rp}]
# the chosen one: picture, stats, affinities, skills
per+=[pic(842,176,370,370,'pk.pic',need_bind='pk.on'),lab(470,186,50,6,OR,bind_text='pk.hp'),lab(690,186,50,6,GR,bind_text='pk.sp')]
for k,t in enumerate(STAT):
    y=246+k*54
    per+=[lab(470,y,46,6,Y,text=t),lab(600,y,46,6,B,bind_text=f'pk.st.{k}',align='right'),{'type':'bar','rect':[620,y+15,210,16],'bind':f'pk.bar.{k}','max':99,'color':GR,'bg':'#40FFFFFF'},{'type':'bar','rect':[620,y+15,210,16],'bind':f'pk.own.{k}','max':99,'color':Y,'bg':'#00000000'}] # green: the part that comes from equipment, as in the game
per+=[box(470,530,740,2,'#40FFFFFF'),box(470,654,740,2,'#40FFFFFF')]
for k,s_ in enumerate(AFF):
    x=525+k*105; g=dict(align='center',bind_text=f'pk.a.{k}')
    per+=[spr(x-26,542,52,52,str(s_),Y,'c'),box(x-42,600,84,46,OR,need_bind=f'pk.wk.{k}'),lab(x,598,50,6,K,need_bind=f'pk.wk.{k}',**g),
     lab(x,598,50,6,GR,need_bind=f'pk.good.{k}',**g),lab(x,598,50,6,B,need_bind='pk.on',hide_bind=f'pk.any.{k}',hide_eq=1,**g)]
for i in range(8):
    x=460+(i//4)*385; y=668+(i%4)*66; n=f'sk.{i}'
    per+=[icons(x,y,n+'.icon',Y,need_bind=n+'.on'),lab(x+66,y-6,36,5,B,304,bind_text=n+'.name',need_bind=n+'.on'),lab(x+66,y+26,34,5,OR,bind_text=n+'.cost',need_bind=n+'.on')]
per+=nav(2)
YAKIN=[{'type':'image','rect':[0,0,1,1],'src_bind':f'rush.{i}','tint':'#01FFFFFF','need_bind':f'rush.{i}.near'} for i in range(4)] # onceden yuklensin
fight=[*YAKIN,*zemin('battle',[215,1080]),*fg('orders',need_bind='mode.list'),lab(40,12,44,6,K,text='Turn order',need_bind='foe.on')]
sira=[]
for i in ('gone',*range(7)):
    x=30 if i=='gone' else 30+i*170; w=158; n=f'turn.{i}'; kay=dict(x_bind=n+'.x'); ilk=i in('gone',0)
    sira+=[box(x,60,w,126,SY if ilk else '#C0FFFFB4',need_bind=n+'.on',**kay),box(x,60,w,8,OR,need_bind=n+'.ally',**kay),box(x,60,w,8,'#FFFF3C1E',need_bind=n+'.enemy',**kay),
     {**lab(x+w//2,70,78,4,Y if ilk else K,bind_text=n+'.name',need_bind=n+'.on',align='center',**kay),'wrap_width':w-6,'max_lines':2,'line_gap':2}]
    if i!='gone': sira+=[lab(x+w//2,146,38,5,B if ilk else KH,text='NOW' if ilk else str(i+1),align='center',need_bind=n+'.on',**kay)]
fight+=sira
COL=[545+k*97 for k in range(7)]
# the Persona under the cursor, in place of the turn order and the enemies; a tag on what hits a weakness
fight+=[box(0,0,1240,200,SY,need_bind='pk.on'),pic(20,10,240,186,'pk.pic',need_bind='pk.on'),*(lab(*r,bind_text='pk.'+n,need_bind='pk.on',align='right' if n=='lv' else 'left') for n,r in dict(name=(275,16,50,7,Y,325),lv=(1204,16,50,6,B),hp=(275,138,46,5,OR),sp=(480,138,46,5,GR)).items())] # an unpublished text would show as a dash
for k,t in enumerate(STAT): fight+=[lab(690+k*106,138,46,5,Y,text=t,need_bind='pk.on'),lab(780+k*106,138,46,5,B,bind_text=f'pk.st.{k}',align='right',need_bind='pk.on')]
for i in range(8):
    x=40+(i//4)*600; y=228+(i%4)*77; n=f'sk.{i}'; g=dict(need_bind=n+'.on')
    fight+=[box(x,y,570,70,SY,**g),icons(x+10,y+6,n+'.icon',Y,**g),lab(x+80,y-5,68,6,B,290,bind_text=n+'.name',**g),lab(x+556,y-4,68,5,B,bind_text=n+'.cost',align='right',**g),
            box(x+362,y+15,46,38,OR,need_bind=n+'.best'),lab(x+385,y+11,38,4,K,text='Wk',align='center',need_bind=n+'.best')]
for k in range(7):
    x=355+k*130; g=dict(align='center',bind_text=f'pk.a.{k}')
    fight+=[spr(x-76,76,48,48,str(AFF[k]),Y,'c',need_bind='pk.on'),box(x-26,79,72,42,OR,need_bind=f'pk.wk.{k}'),lab(x+10,74,46,5,K,need_bind=f'pk.wk.{k}',**g),lab(x+10,74,46,5,GR,need_bind=f'pk.good.{k}',**g),lab(x+10,74,46,5,B,need_bind='pk.on',hide_bind=f'pk.any.{k}',hide_eq=1,**g)]
fight+=[lab(58,232,44,5,Y,text='Enemies',need_bind='foe.on')]+[spr(COL[k]-24,230,48,48,str(s),Y,'c',need_bind='foe.on') for k,s in enumerate(AFF)]
dus=[]
for i in range(5):
    y=288; r=dict(y_bind=f'en.{i}.y') # the rows spread with the number of enemies; protections under the name
    dus+=[box(40,y,1160,50,'#48FFD800',need_bind=f'en.{i}.sel',**r),box(40,y,8,50,Y,need_bind=f'en.{i}.sel',**r)]
    dus+=[lab(58,y,50,5,B,267,bind_text=f'en.{i}.name',need_bind=f'en.{i}.on',y_bind=f'en.{i}.ny'),lab(396,y,50,4,B,bind_text=f'en.{i}.stages',need_bind=f'en.{i}.on',align='right',color_markup=True,**r),
     lab(58,y+42,36,5,'#FF7FE8FF',1122,bind_text=f'en.{i}.aid',need_bind=f'en.{i}.aid.l',**r),lab(58,y+27,24,4,'#FF7FE8FF',432,bind_text=f'en.{i}.aid',need_bind=f'en.{i}.aid.s',**r),
     box(403,y+6,97,38,'#FF46E6F0',need_bind=f'en.{i}.down',**r),lab(451,y+6,38,4,K,text='DOWN',align='center',need_bind=f'en.{i}.down',**r)]
    for k in range(7):
        a=f'en.{i}.a.{k}'; wk=f'en.{i}.wk.{k}'
        dus+=[box(COL[k]-38,y+2,76,46,OR,need_bind=wk,**r),lab(COL[k],y,50,5,K,bind_text=a,need_bind=wk,align='center',**r),
                lab(COL[k],y,50,5,B,bind_text=a,need_bind=f'en.{i}.on',hide_bind=wk,hide_eq=1,align='center',**r)]
    dus+=[box(40,y,1160,50,'#00000000',need_bind='mode.target',on_tap='target.'+str(i),**r)]
fight+=[*fg('orders',need_bind='mode.target'),*dus]
fight+=[lab(40,568,72,7,K,560,bind_text='act.title',need_bind='mode.on',hide_bind='mode.help',hide_eq=1),lab(40,568,72,6,K,920,bind_text='act.help',need_bind='mode.help'),lab(40,568,72,7,K,560,bind_text='act.aim',need_bind='mode.target'),
 *press(980,582,230,62,'Back','mode.back','back')]
# what the fight asks: All-Out Attack, follow-up, run; in place of pressing A or B
fight+=[lab(40,568,72,7,K,1000,bind_text='ask',need_bind='ask.on')]
for i,t in enumerate(('YES','NO')): fight+=[box(40+i*600,678,570,190,'#C0FFFFB4',need_bind='ask.on'),lab(325+i*600,678,190,11,K,text=t,align='center',need_bind='ask.on'),box(25+i*600,660,600,226,'#00000000',need_bind='ask.on',on_tap=f'answer.{i}')]
# the game's own order, from Attack on and down each column, so that Down moves down here too
kom=[[],[]]; dgs=[[],[]]; yet=[[],[]]
for j,(c,t) in enumerate(((3,'Attack'),(4,'Skill'),(5,'Persona'),(6,'Item'),(7,'Escape'),(0,'Analysis'),(1,'Tactics'),(2,'Guard'))):
    x=40+(j//4)*600; y=678+(j%4)*98; n=f'cmd.{c}'
    kom[j//4]+=[box(x,y,570,86,'#C0FFFFB4',need_bind=n+'.on'),box(x-14,y-4,598,94,SY,need_bind=n+'.sel'),*[lab(x+285,y-6,86,z,c,text=t.upper(),align='center',**g) for z,c,g in((8,K,dict(need_bind=n+'.on',hide_bind=n+'.sel',hide_eq=1)),(9,'#FFFFFF1A',dict(need_bind=n+'.sel')))],
            box(x,y,570,86,'#B0FFE61E',need_bind=n+'.shut',hide_bind=n+'.sel',hide_eq=1),box(x-14,y-4,598,94,'#A0101010',need_bind=n+'.shut',hide_bind=n+'.sel',hide_eq=0),box(x-15,y-6,600,98,'#00000000',need_bind=n+'.on',on_tap=f'command.{c}')]
for i in range(12):
    x=40+(i//6)*600; y=672+(i%6)*67; n=f'sw.{i}'
    dgs[i//6]+=[*bant(x,y,570,60,n),box(x,y,8,60,OR,need_bind=n+'.used'),
            *iki(n,lambda c,g:[lab(x+24,y-4,60,6,c,390,bind_text=n+'.name',**g),lab(x+556,y-2,60,5,Y if c==B else K,bind_text=n+'.lv',align='right',**g)]),
            box(x-15,y-4,600,67,'#00000000',need_bind=n+'.on',on_tap=f'switch.{i}')]
for i in range(8): # up to eight Personas: rows a finger can hit
    x=40+(i//4)*600; y=678+(i%4)*98; n=f'sv.{i}'
    dgs[i//4]+=[*bant(x,y,570,88,n),box(x,y,10,88,OR,need_bind=n+'.used'),*iki(n,lambda c,g:[lab(x+26,y-6,86,7,c,400,bind_text=n+'.name',**g),lab(x+556,y-5,86,6,Y if c==B else K,bind_text=n+'.lv',align='right',**g)]),box(x-15,y-6,600,98,'#00000000',need_bind=n+'.on',on_tap=f'switch.{i}')]
for i in range(8):
    x=40+(i//4)*600; y=678+(i%4)*98; n=f'atk.{i}'
    yet[i//4]+=[*bant(x,y,570,88,n),
     *iki(n,lambda c,g:[icons(x+14,y+15,n+'.icon',Y if c==B else K,**g),lab(x+84,y-6,86,6,c,285,bind_text=n+'.name',**g),lab(x+556,y-5,86,5,c,bind_text=n+'.cost',align='right',**g)]),
     box(x+362,y+24,46,38,OR,need_bind=n+'.best'),lab(x+385,y+20,38,4,K,text='Wk',align='center',need_bind=n+'.best'),
     box(x,y,570,86,'#A01A1A1A',need_bind=n+'.poor'),box(x,y,570,86,'#581A1A1A',need_bind=n+'.bad'),box(x-15,y-6,600,98,'#00000000',need_bind=n+'.on',on_tap=f'attack.{i}')]
def belir(W,b,ms=150): return [{**w,'anim':{'group':b,'bind':b,'from':'fade','ms':ms,'easing':'linear','box':[24,654,1192,426]}} for w in W]
for b,L in(('list.ring',kom),('list.stock',dgs),('list.skills',yet)): fight+=belir(L[0]+L[1],b)
bas=len(fight); re=dict(repeat=64,repeat_dy=80,scroll='item')
fight+=[*({**w,**re} for w in bant(46,664,1132,74,'item.{i}')),
 {**spr(70,673,56,56,'63',a='c',need_bind='item.{i}.icon',hide_bind='item.{i}.sel',hide_eq=1),**re},{**spr(70,673,56,56,'63',K,'c',need_bind='item.{i}.mark'),**re}]
for c,g in((B,dict(need_bind='item.{i}.on',hide_bind='item.{i}.sel',hide_eq=1)),(K,dict(need_bind='item.{i}.sel'))):
    fight+=[{**lab(144,661,66,7,c,560,bind_text='item.{i}.name',**g),**re},{**lab(1150,661,66,7,c,bind_text='item.{i}.count',align='right',**g),**re}]
fight+=[{**box(52,660,1120,80,'#00000000',need_bind='item.{i}.on',on_tap='row',payload='{i}'),**re}]
fight[bas:]=belir(fight[bas:],'list.rows'); bas=len(fight)
for i in range(4): # one below the other: up and down go through them in this order in the game
    x=40; y=678+i*98; n=f'ally.{i}'
    fight+=[*bant(x,y,1170,88,n)]
    for c1,c2,c3,g in((B,OR,GR,dict(need_bind=n+'.on',hide_bind=n+'.sel',hide_eq=1)),(K,K,K,dict(need_bind=n+'.sel'))):
        fight+=[lab(x+30,y-9,86,8,c1,500,bind_text=n+'.name',**g),lab(x+850,y-6,86,6,c2,bind_text=n+'.hp',align='right',**g),lab(x+1140,y-6,86,6,c3,bind_text=n+'.sp',align='right',**g)]
    fight+=[box(x,y-6,1170,98,'#00000000',need_bind=n+'.on',on_tap=f'ally.{i}')]
fight[bas:]=belir(fight[bas:],'list.party'); bas=len(fight)
for a in range(1,6): # the enemies once more below, side by side as they stand: the game goes left and right through them, and the rows above are thin for a finger
    w=(1190-20*a)//a
    for i in range(a):
        x=35+i*(w+20); n=f'aim.{a}.{i}'
        fight+=[*bant(x,690,w,220,n),
                *iki(n,lambda c,g:[{**lab(x+w//2,682,220,5 if a>4 else 7,c,bind_text=f'en.{i}.name',align='center',**g),'wrap_width':w-10,'max_lines':3}]),
                box(x-10,680,w+20,240,'#00000000',need_bind=n+'.on',on_tap=f'target.{i}')]
fight[bas:]=belir(fight[bas:],'list.aim')
MX,MY=60,158
def mark(n,x,y,s,**k): return {'type':'image','rect':[x,y,s,s],'src':f'module:p4g:mark/{n}','tint':B,**k}
harita=[*zemin('page',[150],930),lab(60,30,80,9,K,1120,bind_text='place'),
 {'type':'image','rect':[MX,MY,560,770],'src_bind':'map','tint':B},
 *[mark(n,MX-s//2,MY-s//2,s,need_bind=f'{k}.{i}.on',x_bind=f'{k}.{i}.x',y_bind=f'{k}.{i}.y') for k,n,s,c in (('up',4,60,1),('box',7,60,8),('npc',8,56,3)) for i in range(c)],
 *[mark(6,MX-28,MY-28,56,need_bind=f'foe.{i}.on',x_bind=f'foe.{i}.x',y_bind=f'foe.{i}.y') for i in range(15)],
 mark(5,MX-36,MY-36,72,x_bind='me.x',y_bind='me.y',rotate_bind='me.turn'),
 pic(660,190,330,63,'date'),pic(1000,196,120,51,'wday',Y),pic(655,270,315,90,'slot'),pic(1010,256,110,110,'weather'),
 spr(660,400,110,60,'305',Y),pic(800,390,150,76,'lv'),
 spr(660,490,120,62,'301',OR),pic(800,484,290,76,'hp'),
 spr(660,580,115,62,'302',GR),pic(800,574,280,76,'sp'),
 mark(6,664,690,60),lab(750,690,60,6,B,text='Shadow'),mark(7,664,770,60),lab(750,770,60,6,B,text='Treasure'),mark(4,664,850,60),lab(750,850,60,6,B,text='Stairs'),
 *[dict(w,text='Map') if w.get('text')=='Today' else w for w in nav(0)]]
# scenes outside of play: title menu, film, loading, conversation
KEYS=['a','y']
def tus(x,y,w,h,k,**w_): return box(x,y,w,h,'#00000000',on_tap=f'key.{KEYS.index(k)}',**w_)
def star(i,x,y,s,c=B): return {**spr(x-s//2,y-s//2,s,s,'1004',c,'c'),'scale_bind':f'star.{i}'}
SKY='#FF0098FF'
title=[bg('title'),star(1,80,940,260),star(2,1165,120,160),star(3,190,105,110),star(1,1090,760,100),star(0,330,990,60),star(2,760,60,50),star(0,1000,930,170),star(1,250,790,90),star(2,905,130,80),star(3,390,120,60),star(0,620,440,200,SKY)]
for i,(x,y,a) in enumerate(((30,230,'r'),(30,520,'r'),(350,790,'c'),(690,230,'l'),(690,520,'l'))):
    n=1000+(0,1,8,2,3)[i]
    title+=[spr(x,y,520 if i!=2 else 540,130,str(n),SKY,a,hide_bind=f'ttl.{i}.sel',hide_eq=1),spr(x,y,520 if i!=2 else 540,130,str(n),B,a,need_bind=f'ttl.{i}.sel')]+[
            box(x-10,y-60,560,250,'#00000000',on_tap=f'title.{i}')]
title+=[spr(1000,1000,200,56,'1010',B,'r'),tus(960,960,280,120,'y')]
film=[bg('film'),*tv(300,150)]
load=[*zemin('load',[885]),*tv(300,-10),pic(0,618,300,300,'runner',x_bind='run.x',y_bind='run.y'),
 spr(440,930,360,100,'2099',Y,'c')]
say=dict(bind_text='say.{i}',repeat=3)
# conversations and choices share one layout: the portrait where the game has it (520,32 of 960x544, twice the size here), the game's window below
YUZ=pic(360,0,1024,1024,'face',need_bind='face.on',x_bind='face.x',y_bind='face.y',tint_bind='face.level',tint_colors=[f'#{i*17:02X}FFFFFF' for i in range(16)])
GOZ=pic(360,0,1024,256,'lids',need_bind='lids.on',x_bind='face.x',y_bind='lids.y',tint_bind='lids.level',tint_colors=[f'#{i*17:02X}FFFFFF' for i in range(16)])
# line pitch and letter size in the game's proportion: capitals 29 high, 45 apart (1280x720)
SOZ=[pic(0,8,1240,336,'say.frame',need_bind='say.on'),lab(66,48,70,7,'#FF4B2A14',760,bind_text='say.name',need_bind='say.named',color_markup=True),
 *[{**lab(80,110,84,z,B,1120,need_bind='say.{i}.s'+str(z),color_markup=True),**say,'repeat_dy':round(55*z/7)} for z in range(4,8)]]
# the game's dark band and white bar, left of the portrait; two labels, because text takes a tint only from runtime 27 on
ro=dict(repeat=32,repeat_dy=110,scroll='choice',y_bind='opt.y',anim={'group':'opt','bind':'opt.open','from':'bottom','dist':110,'ms':130,'easing':'ease_out','box':[0,384,720,660]})
choose=[*zemin(None,[1080],430),YUZ,GOZ,*SOZ,
 {**box(0,384,720,110,'#EB141414',need_bind='opt.{i}.on'),**ro},{**card(40,393,640,92,B,need_bind='opt.{i}.sel'),'src':'module:p4g:pill/640x92',**ro},
 *[{**lab(360,384,110,z,c,570,bind_text='opt.{i}.text',need_bind='opt.{i}.'+n+str(z),align='center',**k),**ro}
   for z,k in((9,{}),(8,{}),(7,{}),(6,dict(fit_text=False,max_lines=2,line_gap=10))) for n,c in(('s',B),('k',K))], # long ones break into two lines
 {**box(0,384,720,110,'#00000000',need_bind='opt.{i}.on',on_tap='choice',payload='{i}'),**ro}]
talk=[*zemin(None,[1080],430),YUZ,GOZ,*SOZ,pic(1136,239,62,62,'say.ring',need_bind='say.ringing'),tus(0,0,1240,1080,'a')]
# pause menu: the game's own lettering, the chosen entry large
# the top screen's wide stripe (its pixels 285 to 659) goes on in line; the wave runs up in it
kamp=[*zemin(None,[1080]),*[{'type':'image','rect':[x-11,0,w,h],'src':'module:p4g:stripe/'+n,'tint':B,'need_bind':'camp.still',**k} for n,x,w,h,k in(('base',0,655,1080,{}),('wave',154,271,1709,dict(y_bind='wave')),('shade',154,271,1080,{}))],
 {'type':'image','rect':[0,0,1240,1080],'src_bind':'camp.sweep','tint':B,'need_bind':'camp.moving'}] # on their way in and out: in step with the game's own
for i in range(8):
    y=46+i*124; n=f'camp.{i}'
    kamp+=[pic(120,y+18,700,96,n+'.small',need_bind=n+'.on'),pic(96,y+2,900,138,n+'.large',need_bind=n+'.sel'),box(60,y,1120,120,'#00000000',on_tap=n)]
kamp+=[{'type':'image','rect':[0,0,1,1],'src_bind':f'camp.{i}.{n}','tint':'#01FFFFFF','need_bind':'camp.moving'} for i in range(8) for n in('small','large')] # loaded before the entries take their places
idle=[*zemin('idle',[1080],70),spr(970,90,220,220,'1004',B,'c'),star(1,1090,900,170),spr(400,100,100,100,'1004',B,'c'),*tv(300,200)] # settings, saves, name entry: the menu stays on the top screen
start=[*idle,tus(0,0,1240,1080,'a')]
# between the title's two pages the ground above turns from yellow to blue, and the six outlines of the logo grow down into this screen (the logo's middle is 1066 px above it)
def donus(sayfa,ters):
    c=[f'#{255*min(10,20-i if ters else i)//10:02X}{255-175*i//20:02X}{238-238*i//20:02X}{42+213*i//20:02X}' for i in range(21)]
    sayfa+=[box(0,0,1240,1080,'#00000000',need_bind='turn.on',tint_bind='turn.at',tint_colors=c)]
    for i in range(5,-1,-1):
        halka=dict(type='image',src=f'module:p4g:ring/{i}')
        sayfa+=[{**halka,'rect':[0,0,1,1],'tint':'#01FFFFFF'},{**halka,'rect':[-340,-891,1820,580],'pivot':[910,-175],'tint':'#00FFFFFF','need_bind':f'ring.{i}.on','scale_bind':f'ring.{i}.size','tint_bind':f'ring.{i}.hue',
            'tint_colors':[f'#{a}{r}' for r in('007FFF','4AFF00','FF9607','50FFF2','FF0000','FFFFFF') for a in('40','80','C0','FF')]}]
donus(title,True); donus(start,False)
start.append(box(0,0,1240,1080,'#00000000',need_bind='flash',tint_bind='flash',tint_colors=[f'#{i*255//32:02X}FFFFFF' for i in range(33)]))
cal=[bg('calendar'),pic(45,40,270,80,'cal.slot'),pic(80,170,200,54,'cal.wday',K),pic(60,240,240,110,'cal.day',K),pic(80,390,200,200,'cal.sky'),
 pic(40,640,280,330,'cal.month'),pic(60,985,240,50,'cal.year',K),box(350,130,124,155,'#FFFFE600',x_bind='cal.x',y_bind='cal.y')]
for c in range(7):
    renk={0:'#FFB45A5A',6:'#FF5A7D96'}.get(c,'#FF8C8C8C'); x=350+c*124; ry=dict(repeat=6,repeat_dy=155); p=f'cal.{c}.{{i}}'
    cal+=[spr(x+17,70,90,34,str(170+c),renk,'c'),{**pic(x+4,146,116,36,p+'.num',renk,need_bind=p+'.on',hide_bind=p+'.now',hide_eq=1),**ry},{**pic(x+4,146,116,36,p+'.num',K,need_bind=p+'.now'),**ry},
          {**pic(x+22,196,80,80,p+'.sky',need_bind=p+'.on'),**ry}]
# the tilted frames on the way into a dungeon, in the game's order; their centre is on the top screen, 931 px above this one
# each frame's bounds and empty middle in its 1152x816 picture: four strips, so that the middle costs nothing
CERCEVE=(((239, 42, 985, 736), (393, 228, 790, 613)), ((240, 43, 960, 734), (414, 252, 688, 517)), ((246, 46, 989, 745), (453, 288, 715, 541)), ((239, 42, 982, 727), (387, 228, 781, 607)), ((234, 40, 1100, 742), (396, 231, 886, 604)), ((232, 38, 1010, 730), (375, 219, 805, 622)), ((240, 37, 1048, 761), (426, 258, 916, 670)), ((243, 40, 1030, 760), (345, 189, 862, 646)), ((243, 42, 1104, 737), (354, 147, 847, 613)))
def halka(n,b,r=(0,0,1152,816),**k): return {'type':'image','rect':[-38+r[0],-1339+r[1],r[2]-r[0],r[3]-r[1]],'pivot':[576-r[0],408-r[1]],'src_rect':[(v+.25)/t for v,t in zip(r,(1152,816)*2)] if r[2]<1152 else [0,0,1,1],
 'src':f'module:p4g:tunnel/{n}','need_bind':b,'scale_bind':b+'.size','rotate_bind':b+'.angle',**k}
def seritler(n): (x0,y0,x1,y1),(a,b,c,d)=CERCEVE[n]; return (x0,y0,x1,b),(x0,b,a,d),(c,b,x1,d),(x0,d,x1,y1)
tunel=[box(0,0,1240,1080,'#FF000000',tint_bind='fall.ground',tint_colors=['#FF000000',*('#FF'+f'{163+i*4:02X}'*3 for i in range(24))]),
 *[{'type':'image','rect':[0,0,1,1],'src':f'module:p4g:tunnel/{i}','tint':'#01FFFFFF'} for i in range(10)], # loaded 2 s before the fall
 halka(9,'fall.light',tint='#FFA3A3A3'),*[halka(n,f'fall.{i}',r) for i,n in enumerate((2,0,1,2,3,4,5,6,7,1,2,3,4,5,6,7,8,8)) for r in seritler(n)]]
# the shops: one layout, each in the colours and pictures of its own screen
def magaza(ad,susler,tabela,yazi,secim,vurgu,plaka,pano,kenar):
    """susler: pictures on the ground; tabela: its name, up only with the menu; secim: colour of the chosen row; plaka: colour of the buttons"""
    S='#FF141414'; W=[bg(ad),*susler]
    for y,h,g in ((222,470,'sh.split'),(704,258,'sh.split'),(222,740,'sh.whole')): W+=[box(24,y,1192,h,pano,need_bind=g),{'type':'rect','rect':[24,y,1192,h],'color':kenar,'frame':6,'need_bind':g}]
    W+=[{**w,'need_bind':'sh.front'} for w in tabela]
    W+=[card(-14,26,700,84,plaka),lab(40,26,84,7,yazi,630,bind_text='sh.title'),card(800,26,460,84,'#FF2A2A2E'),spr(822,34,58,68,'1'),pic(880,38,330,60,'money')]
    def dugme(x,y,w,h,t,on,act,**k): return [card(x,y,w,h,plaka,need_bind=on),lab(x+w//2,y-5,h,7,yazi,w-20,align='center',need_bind=on,**t),box(x-6,y-14,w+12,h+28,'#00000000',need_bind=on,on_tap=act,**k)]
    # what to sell, or whose equipment
    for i,t in enumerate(('Materials','Weapons','Armor','Accessories','Items')):
        x=24+i*240
        W+=[box(x,140,232,70,'#FF3A2414',need_bind='sh.tabs'),box(x,140,232,70,secim,need_bind=f'sh.tab.{i}'),lab(x+116,140,70,5,vurgu,216,text=t,align='center',need_bind='sh.tabs',hide_bind=f'sh.tab.{i}',hide_eq=1),
            lab(x+116,140,70,5,S,216,text=t,align='center',need_bind=f'sh.tab.{i}'),box(x,130,240,90,'#00000000',need_bind='sh.tabs',on_tap=f'tab.{i}')]
    W+=[*dugme(24,138,150,72,{'text':'L'},'sh.turn','turn.0'),card(190,138,500,72,'#FF2A2A2E',need_bind='sh.turn'),lab(440,138,72,7,B,470,bind_text='sh.who',align='center',need_bind='sh.turn'),*dugme(706,138,150,72,{'text':'R'},'sh.turn','turn.1')]
    for i in range(6): # the shop's menu
        y=240+i*112; n=f'sh.m.{i}'
        W+=[card(60,y,700,94,'#FF2A2A2E',need_bind=n+'.on'),card(60,y,700,94,secim,need_bind=n+'.sel'),lab(410,y,94,9,B,660,bind_text=n+'.name',need_bind=n+'.on',align='center',color_markup=True),box(60,y,700,108,'#00000000',need_bind=n+'.on',on_tap=f'shop.{i}')]
    for i in range(8): # for whom: what they have on
        y=236+i*90; n=f'sh.w.{i}'; g=dict(need_bind=n+'.on',color_markup=True)
        W+=[box(40,y,1160,80,'#FF2A2A2E',need_bind=n+'.on'),box(40,y,1160,80,secim,need_bind=n+'.sel'),lab(66,y,80,8,B,250,bind_text=n+'.name',**g),lab(330,y,80,6,vurgu,460,bind_text=n+'.gear',**g),
            lab(1176,y,80,6,B,370,bind_text=n+'.values',align='right',**g),box(40,y,1160,88,'#00000000',need_bind=n+'.on',on_tap=f'member.{i}')]
    r=dict(repeat=100,repeat_dy=92,scroll='ware'); g=dict(need_bind='sh.{i}.on',color_markup=True)
    W+=[{**box(36,232,1156,86,secim,need_bind='sh.{i}.sel'),**r},{**lab(62,232,86,8,B,700,bind_text='sh.{i}.name',**g),**r},{**lab(900,232,86,6,vurgu,bind_text='sh.{i}.own',align='right',**g),**r},
        {**lab(1170,232,86,7,B,bind_text='sh.{i}.price',align='right',**g),**r},{**box(36,228,1156,92,'#00000000',need_bind='sh.{i}.on',on_tap='ware',payload='{i}'),**r}]
    # how many
    n=dict(need_bind='sh.number')
    W+=[lab(620,250,90,9,B,1100,bind_text='sh.name',align='center',**n),lab(620,360,170,20,secim,bind_text='sh.n',align='center',**n),lab(620,530,50,5,vurgu,bind_text='sh.most',align='center',**n),
        lab(560,600,70,7,vurgu,text='Total',align='right',need_bind='sh.total'),lab(600,600,70,8,B,bind_text='sh.sum',need_bind='sh.total'),
        *[lab(50+k*590,900,50,5,B,560,bind_text=f'sh.need.{k}',need_bind='sh.need.on',color_markup=True) for k in(0,1)]]
    W+=[*dugme(270,390,180,110,{'text':'-1'},'sh.adjust','amount.0'),*dugme(790,390,180,110,{'text':'+1'},'sh.more','amount.1'),card(790,390,180,110,'#FF4A4A4E',need_bind='sh.full'),lab(880,390,110,7,'#FF8C8C90',160,text='+1',align='center',need_bind='sh.full')]
    # the ware at the cursor: the game's line about it; for equipment its values and who can wear it
    W+=[lab(50,716,54,7,secim,860,bind_text='sh.name',need_bind='sh.info'),lab(1190,716,54,6,vurgu,bind_text='sh.owned',align='right',need_bind='sh.info'),
        *[{**lab(50,y,48,z,B,bind_text=n,need_bind=n+'.on'),'wrap_width':1140,'max_lines':2,'line_gap':10} for n,z,y in(('sh.about',6,784),('sh.long',5,778))],
        lab(50,856,50,6,B,560,bind_text='sh.v.0',need_bind='sh.v.on',color_markup=True),lab(640,856,50,6,B,550,bind_text='sh.v.1',need_bind='sh.v.on',color_markup=True),
        lab(50,906,44,5,vurgu,560,bind_text='sh.worn',need_bind='sh.worn.on'),lab(1190,906,44,5,vurgu,560,bind_text='sh.fits',need_bind='sh.fits.on',align='right')]
    W+=[*dugme(24,980,300,78,{'text':'Back'},'sh.back','back'),*dugme(916,980,300,78,{'text':'OK'},'sh.fine','fine')]
    for i in range(3): W+=dugme(24+i*404,980,384,78,{'bind_text':f'opt.{i}.text'},f'sh.ask.{i}','choice',payload=str(i))+[card(24+i*404,980,384,78,B,need_bind=f'sh.pick.{i}'),lab(216+i*404,975,78,7,K,364,bind_text=f'opt.{i}.text',align='center',need_bind=f'sh.pick.{i}')]
    return W
# a battle's result: the top screen has the gains, this one how the party stands and what is left to the next level
sonuc=[*zemin('page',[150],930),lab(60,30,80,9,K,text='Next level')]
for i in range(4):
    y=162+i*102; n=f'won.{i}'; g=dict(need_bind=n+'.on')
    sonuc+=[pic(34,y,96,96,n+'.pic',**g),lab(146,y+2,50,7,B,250,bind_text=n+'.name',**g),lab(146,y+52,40,5,DIM,bind_text=n+'.lv',need_bind=n+'.same'),lab(146,y+52,40,5,OR,bind_text=n+'.lv',need_bind=n+'.up')]
    for k,(t,r) in enumerate((('hp',OR),('sp',GR))):
        sonuc+=[lab(420,y-4+k*47,36,5,r,300,bind_text=f'{n}.{t}',**g),{'type':'bar','rect':[420,y+37+k*47,300,9],'bind':f'{n}.{t}.bar','max':1000,'color':r,'bg':'#40FFFFFF',**g}]
    sonuc+=[lab(1200,y+2,46,6,Y,bind_text=n+'.gain',align='right',need_bind=n+'.same'),lab(1200,y+2,46,6,OR,bind_text=n+'.gain',align='right',need_bind=n+'.up'),lab(1200,y+47,36,5,B,bind_text=n+'.next',align='right',**g),
        {'type':'bar','rect':[800,y+85,400,10],'bind':n+'.way','max':1000,'color':Y,'bg':'#40FFFFFF',**g}]
L=dict(y_bind='grew.y') # the list starts right below the party
sonuc+=[box(40,576,1160,2,'#40FFFFFF',**L)]
for i in range(12):
    x=40+i//6*600; y=588+i%6*56; n=f'grew.{i}'; g=dict(need_bind=n+'.on',**L); same=dict(need_bind=n+'.same',**L); up=dict(need_bind=n+'.up',**L)
    sonuc+=[lab(x,y,46,5,B,215,bind_text=n+'.name',**g),lab(x+325,y,46,5,DIM,bind_text=n+'.lv',align='right',**same),lab(x+325,y,46,5,OR,bind_text=n+'.lv',align='right',**up),
        lab(x+560,y,46,5,B,bind_text=n+'.next',align='right',**same),lab(x+560,y,46,5,OR,bind_text=n+'.gain',align='right',**up),
        {'type':'bar','rect':[x,y+44,560,9],'bind':n+'.way','max':1000,'color':Y,'bg':'#28FFFFFF',**g}]
sonuc+=[spr(350,980,60,70,'1'),pic(420,980,500,70,'money')]
SAL=dict(x_bind='sway') # sways like the stripes of the other pages
silah=magaza('armory',[{**spr(660,30,600,484,'3035','#FF8A4200'),**SAL}],[spr(800,560,400,240,'3001',B,'c'),spr(800,800,260,80,'3002','#FFFFC82A'),spr(960,860,260,80,'3003','#FFFFC82A')],K,'#FFFFC82A','#FFFFB450','#FFFFA014','#C80C0A0A','#FFFF9600')
eczane=magaza('pharmacy',[{**spr(860,60,380,460,'4003',a='c'),**SAL},{**spr(-60,700,360,420,'4003',a='c'),**SAL}],[spr(790,330,400,400,'4001',a='c')],K,'#FFFFF05A','#FFFFC46E','#FFFFB41E','#F0680000','#FF960E0A')
kitap=magaza('books',[{**spr(1080,112,110,108,'5003','#FF684420','c'),**SAL},{**spr(1080,112,110,108,'5002',B,'c'),**SAL}],[spr(820,260,360,360,'5001','#FFFFF03C','c'),spr(890,660,220,280,'5003','#FF9A6A28','c'),spr(890,660,220,280,'5002',B,'c')],K,'#FFFFC800','#FFFFE08C','#FFFFC800','#F04A2E14','#FF684420')
manav=magaza('market',[{**spr(1020,-40,300,300,'6001','#FF7FB000','c'),**SAL},{**spr(-70,860,260,260,'6004',a='c'),**SAL},{**spr(700,930,230,230,'6003',a='c'),**SAL}],[spr(830,250,340,110,'6008','#FFEBFF00','c'),spr(800,620,260,300,'6003',a='c'),spr(960,640,260,300,'6004',a='c'),spr(1010,420,170,190,'6005',a='c')],K,'#FFFFC800','#FFFFC800','#FFFFC800','#F05A3200','#FF8C6E00')
takas=magaza('trade',[{**spr(700,20,420,560,'7008','#FF6428FF','c'),**SAL},{**spr(-60,640,420,560,'7009','#FF6428FF','c'),**SAL}],[spr(850,260,280,280,'7002',a='c'),spr(790,480,220,220,'7003',a='c'),spr(980,560,220,220,'7004',a='c'),spr(800,740,320,200,'7006','#FFB478FF','c')],K,'#FFE6FF00','#FFDCB4FF','#FFE6FF00','#F0500AA0','#FFC814DC')
kiyafet=magaza('costume',[{**spr(1000,60,260,520,'8004',a='c'),**SAL},{**spr(-60,700,700,300,'8005',a='c'),**SAL}],[spr(790,300,400,130,'8001',a='c'),spr(30,690,1180,252,'8005')],B,'#FFFF96DC','#FFFFB4E6','#FF7D1464','#F0500F46','#FFC83CA0')
# the list of saved games: a yellow backdrop as in the game, the chosen one on a black band
r=dict(repeat=16,repeat_dy=150,scroll='slot'); g=dict(color_markup=True)
kayitlar=[bg('menu'),{**box(0,114,1240,142,'#F0141414',need_bind='slot.{i}.sel'),**r},{**card(26,122,126,126,'#FFFFE632',need_bind='slot.{i}.sel'),**r},{**card(36,132,106,106,'#A0FFF08C',need_bind='slot.{i}.off'),**r},
 {**lab(89,132,106,14,K,bind_text='slot.{i}.n',align='center'),**r},{**lab(190,120,64,8,B,460,bind_text='slot.{i}.date',**g),**r},{**lab(1204,120,64,6,B,560,bind_text='slot.{i}.time',align='right',**g),**r},
 {**lab(190,184,60,7,B,640,bind_text='slot.{i}.place',**g),**r},{**lab(1204,184,60,6,B,360,bind_text='slot.{i}.who',align='right',**g),**r},
 {**box(0,110,1240,150,'#00000000',on_tap='slot',payload='{i}'),**r},card(-14,18,760,78,'#FF2A2A2E'),lab(40,18,78,8,Y,680,text='Saved data'),card(940,18,280,78,'#FF2A2A2E'),lab(1080,18,78,7,B,align='center',text='Back'),box(920,0,320,108,'#00000000',on_tap='back')]
kayitlar[1:]=[{**w,'anim':{'group':'save.list','bind':'save.list','from':'fade','ms':130,'easing':'linear','box':[0,0,1240,1080]}} for w in kayitlar[1:]]
# the game's way in: on black a yellow disc grows out of its place on the top screen, 770 px above this one, then the plain yellow turns into the page's ground
kayitlar+=[box(0,0,1240,1080,'#FF000000',need_bind='save.open'),{'type':'image','rect':[-583,-1370,1200,1200],'pivot':[600,600],'src':'module:p4g:disc','tint':'#FFFFED11','need_bind':'save.open','scale_bind':'save.disc'},
 *[{'type':'rect','rect':[0,0,1240,1080],'color':'#00000000','bg':f'#{i*255//32:02X}FFED11','need_bind':f'save.glow.{i}'} for i in range(1,33)]]
# the page of the Persona chosen in the list, or on the card, on the top screen
def kisi(vurgu,plaka,cizgi,bar):
    g=dict(need_bind='pk.on')
    W=[box(150,34,1066,96,plaka,**g),box(150,130,1066,4,cizgi,**g),lab(176,34,96,12,vurgu,760,bind_text='pk.name',**g),lab(1194,34,96,9,B,bind_text='pk.lv',align='right',**g),pic(150,146,440,440,'pk.pic',need_bind='pk.pic.on')]
    g=dict(need_bind='pk.pic.on')
    for k,t in enumerate(STAT):
        y=176+k*76
        W+=[lab(640,y,56,8,vurgu,text=t,**g),lab(810,y,56,8,B,bind_text=f'pk.st.{k}',align='right',**g),{'type':'bar','rect':[840,y+18,370,20],'bind':f'pk.bar.{k}','max':99,'color':bar,'bg':'#40FFFFFF',**g}]
    W+=[box(150,594,1066,130,plaka,**g)]
    for k,s_ in enumerate(AFF):
        x=226+k*152; h=dict(align='center',bind_text=f'pk.a.{k}')
        W+=[spr(x-28,602,56,56,str(s_),B,'c',**g),box(x-52,666,104,50,OR,need_bind=f'pk.wk.{k}'),lab(x,666,50,7,K,need_bind=f'pk.wk.{k}',**h),
         lab(x,666,50,7,vurgu,need_bind=f'pk.good.{k}',**h),lab(x,666,50,7,B,hide_bind=f'pk.any.{k}',hide_eq=1,**g,**h)]
    for i in range(8):
        x=150+(i//4)*538; y=740+(i%4)*82; n=f'sk.{i}'; g=dict(need_bind=n+'.on')
        W+=[card(x,y,528,72,plaka,**g),icons(x+10,y+8,n+'.icon',vurgu,**g),lab(x+76,y,72,7,B,306,bind_text=n+'.name',**g),lab(x+514,y,72,5,vurgu,bind_text=n+'.cost',align='right',**g)]
    return W
# Velvet Room: the game's own cogwheel, vine and lettering
VM='#FF3C64FF'
velvet=[bg('velvet'),*({**spr(x,y,s,s,'9038','#48285AFF','c'),'rotate_bind':f'turn.{i}'} for i,(x,y,s) in enumerate(((-240,-260,620),(910,760,620),(900,-310,460)))),
 spr(-6,0,150,1080,'9037',VM,'c'),{**spr(312,120,740,152,'9039',VM,'c'),'need_bind':'study.idle'},lab(682,318,60,8,'#FFD2FF1E',text='Your Personas',align='center',need_bind='own.0.on'),lab(982,318,60,8,'#FFD2FF1E',text='Your Personas',align='center',need_bind='few.0.on'),
 *[w for i in range(6) for y,n in [(400+i*104,f'room.{i}')] for w in(card(150,y,580,90,'#E0141E8C',need_bind=n+'.on'),card(150,y,580,90,'#FFD2FF1E',need_bind=n+'.sel'),*[lab(174,y,90,7,c,540,bind_text=n,need_bind=n+k) for c,k in((B,'.open'),('#FF141E8C','.sel'),('#FF8C96D2','.shut'))],box(150,y-7,580,104,'#00000000',need_bind=n+'.on',on_tap=f'room.{i}'))],
 *[w for i in range(8) for n in [f'fan.{i}'] for w in(pic(0,0,244,308,n,need_bind=n+'.on',x_bind=n+'.x',y_bind=n+'.y'),pic(0,0,244,308,n+'.lit',need_bind=n+'.sel',x_bind=n+'.x',y_bind=n+'.y'),box(0,0,244,308,'#00000000',need_bind=n+'.on',x_bind=n+'.x',y_bind=n+'.y',on_tap=f'room.{i}'))],
 *[w for i in range(12) for y,n in [(400+i*52,f'few.{i}')] for w in(box(748,y,468,46,'#B0141E8C',need_bind=n+'.on'),lab(764,y,46,6,B,310,bind_text=n+'.name',need_bind=n+'.on'),lab(1200,y,46,6,'#FFD2FF1E',bind_text=n+'.lv',align='right',need_bind=n+'.on'))],
 *[w for i in range(12) for x,y,n in [(150+i//6*538,400+i%6*104,f'own.{i}')] for w in(card(x,y,528,90,'#E0141E8C',need_bind=n+'.on'),lab(x+24,y,90,8,B,335,bind_text=n+'.name',need_bind=n+'.on'),lab(x+508,y,90,6,'#FFD2FF1E',bind_text=n+'.lv',align='right',need_bind=n+'.on'))],*kisi('#FFD2FF1E','#E0141E8C',VM,'#FFB4DCFF')]
kartlar=[bg('menu'),box(126,146,1114,440,'#E6141414'),box(0,0,126,1080,'#30FFFFFF'),*kisi(Y,'#FF141414',OR,Y)]
def uzun(x,y,w,h,s,c,b,n=2,orta=0,**k): return {**lab(x,y,h,s,c,bind_text=b,**k),'text_center_h':orta,'wrap_width':w,'max_lines':n,'line_gap':4}
# a Persona with eight skills learns a new one: which to forget
SOL='#A0FFFFB4'
ogren=[*zemin(None,[],-116),box(150,28,1090,104,'#FF1E1E1E'),box(150,132,1090,6,OR),lab(180,28,104,12,Y,720,bind_text='in.name'),lab(1204,28,104,9,B,bind_text='in.side',align='right'),
 lab(160,142,64,7,K,1000,text='Forget which skill?'),box(160,742,1056,300,'#FF1E1E1E'),box(160,742,10,300,OR),lab(200,756,70,9,Y,980,bind_text='ln.name')]
ogren+=[{**uzun(200,836,990,48,7,B,'ln.about',3),'line_gap':12},lab(1190,966,64,6,Y,text='Tap it again to forget it',align='right',need_bind='ln.hint')]
for i in range(9):
    n=f'ln.{i}'; x,y,w=(160+i//4*536,316+i%4*104,520) if i<8 else (160,212,1056); u=136 if i>7 else 0
    ogren+=[*bant(x,y,w,92,n),*iki(n,lambda c,k: [icons(x+14+u,y+18,n+'.icon',c,**k),lab(x+80+u,y,92,7,c,305 if i<8 else 560,bind_text=n+'.name',**k),lab(x+w-14,y,92,5,c,bind_text=n+'.cost',align='right',**k)]),
     *([box(x+14,y+22,112,48,OR,need_bind=n+'.on'),lab(x+70,y+22,48,6,K,text='NEW',align='center',need_bind=n+'.on')] if i>7 else []),box(x-8,y-6,w+16,104,'#00000000',on_tap=f'forget.{i}')]
# the pause menu's own pages: the skill, item, equipment, Persona or link the cursor above is on; black on the game's pale strips
ic=[*zemin(None,[],-116),box(150,28,1090,104,'#FF1E1E1E'),box(150,132,1090,6,OR),lab(180,28,104,12,Y,720,bind_text='in.name'),lab(1204,28,104,9,B,bind_text='in.side',align='right')]
for k,t in enumerate(STAT):
    x=160+k*212; g=dict(need_bind='in.sheet')
    ic+=[box(x,154,202,66,SOL,**g),box(x,154,78,66,OR,**g),lab(x+39,154,66,7,K,text=t,align='center',**g),lab(x+140,154,66,9,K,bind_text=f'in.st.{k}',align='center',**g)]
for k,s_ in enumerate(AFF):
    x=160+k*151; g=dict(need_bind='in.sheet'); h=dict(align='center',bind_text=f'in.a.{k}')
    ic+=[box(x,234,142,66,SOL,**g),spr(x+6,239,56,56,str(s_),KH,'c',**g),box(x+64,240,72,54,K,need_bind=f'in.wk.{k}'),lab(x+100,238,56,7,Y,need_bind=f'in.wk.{k}',**h),lab(x+100,238,56,6,K,need_bind=f'in.any.{k}',**h)]
for i in range(8):
    y=316+i*94; n=f'in.sk.{i}'; g=dict(need_bind=n+'.on')
    ic+=[box(160,y,1056,86,SOL,**g),icons(172,y+15,n+'.icon',KH,**g),lab(242,y,48,6,K,296,bind_text=n+'.name',**g),lab(242,y+46,36,5,KH,bind_text=n+'.cost',**g),uzun(545,y,665,36,5,K,n+'.about',orta=86,**g)]
g=dict(need_bind='in.thing')
ic+=[box(160,156,1056,270,SOL,**g),uzun(190,184,1000,54,8,K,'in.about',4,**g)]
for i in range(4):
    y=450+i*150; n=f'in.p.{i}'; g=dict(need_bind=n+'.on')
    ic+=[box(160,y,1056,136,SOL,**g),lab(190,y,136,9,K,280,bind_text=n+'.name',**g)]
    for k,(t,r) in enumerate((('hp','#FFFF7814'),('sp','#FF28AA50'))): ic+=[lab(500+k*360,y+16,54,6,K,340,bind_text=f'{n}.{t}',**g),{'type':'bar','rect':[500+k*360,y+86,330,22],'bind':f'{n}.{t}.bar','max':1000,'color':r,'bg':K,**g}]
for k,t in enumerate(('Weapon','Armor','Accessory')):
    y=156+k*194; n=f'in.g.{k}'; g=dict(need_bind='in.gear')
    ic+=[box(160,y,1056,184,SOL,**g),box(160,y,230,56,OR,**g),box(160,y,230,56,K,need_bind=n+'.sel'),lab(275,y,56,6,K,210,text=t,align='center',need_bind='in.gear',hide_bind=n+'.sel',hide_eq=1),lab(275,y,56,6,Y,210,text=t,align='center',need_bind=n+'.sel'),
        lab(410,y,56,8,K,780,bind_text=n+'.name',**g),lab(180,y+58,48,6,K,1020,bind_text=n+'.values',**g),uzun(180,y+(104 if k<2 else 60),1020,36,5,K,n+'.about',orta=78 if k<2 else 120,**g)]
g=dict(need_bind='in.new')
ic+=[box(160,742,1056,300,'#FF1E1E1E',**g),box(160,742,10,300,OR,**g),lab(200,756,70,9,Y,980,bind_text='in.new.name',**g),lab(200,832,60,7,B,980,bind_text='in.new.values',color_markup=True,**g),uzun(200,908,990,44,6,B,'in.new.about',3,**g)]
ic+=[box(160,152,1056,72,SOL,need_bind='in.link'),lab(180,156,64,7,K,1020,text='Your Personas of this Arcana',need_bind='in.l.some'),lab(180,156,64,7,K,1020,text='You carry no Persona of this Arcana',need_bind='in.l.none')]
for i in range(4):
    x=160+i%2*534; y=236+i//2*412; n=f'in.l.{i}'; g=dict(need_bind=n+'.on')
    ic+=[box(x,y,522,398,SOL,**g),pic(x+76,y,370,370,n+'.pic',**g),box(x,y+330,522,68,'#FF1E1E1E',**g),lab(x+18,y+330,68,7,B,360,bind_text=n+'.name',**g),lab(x+506,y+330,68,6,Y,bind_text=n+'.lv',align='right',**g)]
# quests: the game's window of six rows, blanks included; below them what the one under the cursor is about
for i in range(6):
    n=f'in.q.{i}'; y=152+i*90
    ic+=[*bant(160,y,1040,82,n),*iki(n,lambda c,k: [lab(184,y,82,7,Y if c==B else c,bind_text=n+'.no',**k),lab(284,y,82,7,c,740,bind_text=n+'.name',**k),lab(284,y,82,7,'#FF8C8C8C' if c==B else KH,bind_text=n+'.blank',**k)]),
     box(1056,y+17,128,48,OR,need_bind=n+'.new'),lab(1120,y+17,48,6,K,text='NEW',align='center',need_bind=n+'.new'),
     box(1036,y+17,148,48,'#FF8C8C8C',need_bind=n+'.done'),lab(1110,y+17,48,6,K,text='DONE',align='center',need_bind=n+'.done'),box(160,y-4,1040,90,'#00000000',need_bind=n+'.on',on_tap=f'quest.{i}')]
g=dict(need_bind='in.q.on')
ic+=[box(1210,152,10,532,'#50000000',need_bind='in.q.more'),box(1210,0,10,80,'#FF1E1E1E',need_bind='in.q.more',y_bind='in.q.y'),
 box(160,712,1056,330,'#FF1E1E1E',**g),box(160,712,10,330,OR,**g),lab(200,726,70,8,Y,980,bind_text='in.q.name',**g),{**uzun(200,806,990,48,7,B,'in.q.about',4,**g),'line_gap':10}]
for i in range(6):
    n=f'in.o.{i}'; y=160+i*148
    ic+=[*bant(160,y,1056,132,n),*iki(n,lambda c,k: [lab(204,y,132,9,c,960,bind_text=n+'.name',**k)]),box(160,y-8,1056,148,'#00000000',need_bind=n+'.on',on_tap=f'option.{i}')]
wait=[*load,
 lab(620,1030,40,4,B,bind_text='module_error_message',need_bind='module_error',align='center')]
# the map of the town: the game's round edge with the places along it; the map and the photo stay above
def kenar(y,r=680): return round((r*r-(y-540)**2)**.5-250)
sehir=[*zemin(None,[1080]),{'type':'image','rect':[0,0,432,1080],'src':'module:p4g:town/arc','tint':B},
 pic(24,330,300,57,'date'),pic(24,404,104,44,'wday',Y),pic(24,470,300,86,'slot'),pic(90,585,150,150,'weather')]
for r in range(8):
    y=48+r*123; x=kenar(y+61); n=f'town.{r}'
    sehir+=[box(x+26,y+16,1240-x-26,92,'#FFFFFF81',need_bind=n+'.on'),pic(x+66,y+31,600,64,n+'.name','#FFB84800',need_bind=n+'.on'),
     box(x-46,y,1240-x+46,123,'#FF2D2D2D',need_bind=n+'.sel'),pic(x+66,y+31,600,64,n+'.name',need_bind=n+'.sel'),box(0,y,1240,123,'#00000000',on_tap=n)]
pages=[('wait',wait),('home',home),('forecast',fc),('persona',per),('battle',fight),('choice',choose),('map',harita),('title',title),('start',start),('film',film),('loading',load),('camp',kamp),('talk',talk),('idle',idle),('calendar',cal),('tunnel',tunel),('result',sonuc),('saves',kayitlar),('velvet',velvet),('cards',kartlar),('inside',ic),('town',sehir),('learn',ogren),('armory',silah),('pharmacy',eczane),('books',kitap),('market',manav),('trade',takas),('costume',kiyafet)]
# 60 Hz: the runtime draws every sample only while a group slides, so an invisible 1 px group never arrives
for n,W in pages: x={'home':700,'talk':550,'choice':550,'camp':300}.get(n,0); W.append(box(x,0,1,1,'#01000000',anim={'group':'hz','bind':'hz','from':'fade','ms':5000,'easing':'linear','box':[x,0,1,1]})) # inside the moving stripes: an area of its own takes one of the four
# the closing circle stands on every page as an invisible dot: Eden Duo drops pictures not drawn for long, and it cannot wait for its
hazir=(*(f'say/{i}' for i in(*range(10),*range(11,18))),*(f'next/{i}' for i in range(9)),*(f'lines/{i}' for i in range(4)),*(f'sweep/i{i}' for i in range(3,18)),*(f'sweep/o{i}' for i in range(8)),*(f'stripe/{i}' for i in('base','wave','shade')))
# Eden Duo keeps 64 MB of pictures, the font's own among them: once that is dropped its built-in pixel font shows. The tunnel's ten large ones need the room
for ad,W in pages: W+=[{'type':'image','rect':[0,0,1,1],'src':k,'tint':'#01FFFFFF'} for k in('module:p4g_font',*('module:p4g:'+k for k in('iris','dash','disc','cut',*(hazir if ad!='tunnel' else ())))) ]
# the game's fade, over everything: flat, a sliding curtain, a closing circle
KB=dict(tint_bind='fade.white',tint_colors=['#FF000000','#FFFFFFFF'])
# while pages of the pause menu come and go: the backdrop above, the stripes and the arrow ahead of them (the game's own movements)
YOL=[{'type':'image','rect':[0,0,1240,1080],'src_bind':'way','tint':B,'need_bind':'way.on'},
 *[{'type':'image','rect':[0,0,1038,1080],'src_bind':f'arrow.{i}','tint':B,'need_bind':f'arrow.{i}.on','x_bind':'arrow.x'} for i in range(1,5)]]
YAKIN=[{'type':'image','rect':[0,0,1,1],'src_bind':k,'tint':'#01FFFFFF','need_bind':'way.near'} for k in(*[f'way.{i}' for i in range(20)],*[f'arrow.{i}' for i in range(1,5)])]
# the way into a battle: the map goes dark; the lower edge of the game's growing window comes down here and leaves the battle's page behind it
SARI2='#FFFFCD00'
# All-Out Attack: the top screen's planes of colour run through here, up and down
fight+=[*({'type':'image','rect':[0,0,1240,1080],'src_bind':f'rush.{i}','tint':B,'need_bind':f'rush.{i}.on','y_bind':f'rush.{i}.y'} for i in range(4))]
KAR=[{'type':'image','rect':[-91,-163,1400,1220],'pivot':[700,-764],'src':'module:p4g:dash','tint':'#00FFFFFF','need_bind':'dash.on','scale_bind':'dash.size','tint_bind':'dash.veil','tint_colors':[f'#{i*255//8:02X}FFFFFF' for i in range(9)]},
 # the results: the top screen's two circles run on down here, then the colour leaves the page; on the way out the diagonal black edge
 *[{'type':'image','rect':[x-600,y-600,1200,1200],'pivot':[600,600],'src':'module:p4g:disc','tint':SARI2,'need_bind':'spill.on','scale_bind':'spill.size'} for x,y in((50,-1374),(1122,-931))],
 box(0,0,1240,1080,'#00000000',need_bind='spill.glow',tint_bind='spill.glow',tint_colors=[f'#{i*255//32:02X}'+SARI2[3:] for i in range(33)]),
 {'type':'image','rect':[0,0,2320,1080],'src':'module:p4g:cut','tint':'#FF000000','need_bind':'cut.on','x_bind':'cut.x'},
 *[{'type':'rect','rect':[0,0,1240,1080],'color':'#00000000','bg':f'#{i*255//32:02X}000000','need_bind':f'fade.step.{i}'} for i in range(1,32)],
 box(0,0,1240,1080,'#00000000',need_bind='fade.flat',tint_bind='fade.level',tint_colors=[f'#{i*255//32:02X}{c}' for c in('000000','FFFFFF') for i in range(33)]),
 box(0,0,1240,1080,'#FF000000',need_bind='fade.wipe',x_bind='fade.at',**KB),
 # the circle is centred on the top screen, 927 px above this one: the picture is its lower part, boxes fill the rest
 {'type':'image','rect':[-341,-195,1900,468],'pivot':[950,-732],'src':'module:p4g:iris','tint':'#FF000000','need_bind':'fade.iris','scale_bind':'fade.size',**KB},
 box(0,-928,1240,2100,'#FF000000',need_bind='fade.iris',y_bind='fade.edge',**KB)]
# the static of a skipped scene: grain, two fixed and four rolling bands (the game's 544 lines are 1080 here)
def kar(src,r,a,**k): return {'type':'image','rect':r,'src':'module:p4g:static/'+src,'tint':'#00FFFFFF','need_bind':'skip.on','tint_bind':'skip.level','tint_colors':[f'#{int(a*i/10):02X}FFFFFF' for i in range(11)],**k}
KASET=[kar('grain',[-256,-256,1752,1592],255,fill='tile',x_bind='skip.x',y_bind='skip.y'),*[kar('band',[-256,y,1752,117],255,x_bind='skip.x') for y in(-30,995)],
 *[kar('band',[-256,0,1752,117],140,x_bind='skip.x',y_bind=f'skip.{i}') for i in range(4)]]
for n,W in pages: W+=(YOL if n in('home','forecast','persona','map','inside') else [])+YAKIN+(KAR if n!='tunnel' else [])+KASET # the static is above the curtain in the game too
# every key the module publishes, collected from what the widgets read
binds=set()
def topla(w):
    n=w.get('repeat',0)
    for k in('bind','bind_text','src_bind','need_bind','hide_bind','x_bind','y_bind','rotate_bind','scale_bind','tint_bind'):
        v=w.get(k)
        if v and not v.startswith('module_error'): binds.update(v.replace('{i}',str(i)) for i in range(n)) if '{i}' in v else binds.add(v)
for _,W in pages: [topla(w) for w in W]
BTN={'a':'A','b':'B','x':'X','y':'Y','l':'L','r':'R'}
SCROLL={'saves':('slot',[0,110,1240,970],'slot.count',150,'slot.at'),'forecast':(DAY,[40,222,1160,700],'day.count',108),'choice':('choice',[0,384,720,660],'opt.count',110,'opt.at'),'battle':('item',[40,660,1160,400],'item.count',80,'item.at'),**{n:('ware',[30,228,1180,462],'sh.count',92,'sh.at') for n in('armory','pharmacy','books','market','trade','costume')}}
assert not [w for _,W in pages for w in W if w['type'] in('label','value','button') and any(k in w for k in('tint','tint_bind','scale_bind'))] # min_runtime 22 ignores them
M={'format':1,'title_id':'010062B01525C000','name':'Persona 4 Golden Dual','min_runtime':22,'requires_module':True,'poll_hz':60,'anim_hz':60,
 'canvas_w':1240,'canvas_h':1080,'background':Y,'font':'file:p4g_font.txt','font_atlas':'module:p4g_font',
 'module':{'abi':1,'build_ids':['66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24],'libraries':{}},
 'load_plan':'guest/66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24+'/load-plan.json',
 'module_outputs':sorted(binds|{'ui.page','hz','day.count','per.count','opt.count','opt.at','sh.count','sh.at','slot.count','slot.at','item.count','item.at','drv.pending',*('drv.'+b for b in BTN)}),
 'actions':{**{f'page.{i}':{'kind':'module','action':'page','argument':i} for i in(1,2,3)},'persona':{'kind':'module','action':'persona','argument':'$payload'},
  'choice':{'kind':'module','action':'choice','argument':'$payload'},'slot':{'kind':'module','action':'slot','argument':'$payload'},'ware':{'kind':'module','action':'ware','argument':'$payload'},'fine':{'kind':'module','action':'fine'},
  **{f'amount.{i}':{'kind':'module','action':'amount','argument':v} for i,v in enumerate((-1,1))},**{f'turn.{i}':{'kind':'module','action':'turn','argument':v} for i,v in enumerate((-1,1))},'row':{'kind':'module','action':'row','argument':'$payload'},'back':{'kind':'module','action':'back'},
  **{f'{a}.{i}':{'kind':'module','action':a,'argument':i} for a,c in(('command',8),('attack',8),('switch',12),('target',5),('ally',4),('title',5),('key',len(KEYS)),('camp',8),('town',8),('shop',6),('room',8),('member',8),('tab',5),('answer',2),('forget',9),('quest',6),('option',6)) for i in range(c)},
  **{'press.'+b:{'kind':'button','button':v,'frames':5,'enabled_bind':'drv.'+b} for b,v in BTN.items()}},
 'enforce':[{'action':'press.'+b,'every_ms':1} for b in BTN],'enforce_gate':{'point':'drv.pending','max':1},
 'haptics':{'enabled':True,'respect_system':True,'tap':'click'},
 'pages':[{'id':n,'title':n.upper(),'widgets':W,**({'scrolls':[{'id':SCROLL[n][0],'rect':SCROLL[n][1],'count_bind':SCROLL[n][2],**({'follow_bind':SCROLL[n][4]} if len(SCROLL[n])>4 else {}),'row_h':SCROLL[n][3],'bar':Y if n!='saves' else '#00000000','bar_track':'#33FFFFFF' if n!='saves' else '#00000000','bar_w':8}]} if n in SCROLL else {})} for n,W in pages],
 'page_binds':[{'point':'ui.page','equals':i+plain,'when_equal':{'page':n,**({'transition':'fade','duration_ms':300 if n in('title','start') else 130} if not plain and n not in('battle','choice','tunnel') else {})}} for plain in(0,32) for i,(n,_) in enumerate(pages)]}
# so that the first way into a page never waits for its pictures; the shops and the tunnel load theirs when they come up
def resimler(o):
    if isinstance(o,dict): return [o.get('src')]*str(o.get('src','')).startswith('module:')+[r for v in o.values() for r in resimler(v)]
    return [r for v in o for r in resimler(v)] if isinstance(o,list) else []
M['preload']=list(dict.fromkeys(r for n in('title','start','home','battle') for r in resimler(M['pages'][n] if isinstance(M['pages'],dict) else next(p for p in M['pages'] if n in(p.get('id'),p.get('name'))))))
json.dump(M,open(G+'manifest.json','w'),indent=1); open(G+'p4g_font.txt','w').write('P4GFONT\n')
