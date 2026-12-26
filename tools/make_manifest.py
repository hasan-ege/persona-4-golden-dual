"""Writes the companion's manifest (1240x1080). Art and font are read from the game at runtime, never shipped."""
import json,os,re
G='overlay/packages/Persona4Golden/dualscreen/'
Y,K,B='#FFFFD800','#FF1A1A1A','#FFFFFFFF'
OR,GR,RED,DIM='#FFFF9628','#FF5ADC78','#FFFF5A3C','#FF8C8C8C'
FILL='module:p4g:fill'
def spr(x,y,w,h,ids,c=None,a='l',**k): return {'type':'image','rect':[x,y,w,h],'src':f'module:p4g:row/{w}x{h}/{a}/{ids}','tint':c or B,**k}
def pic(x,y,w,h,b,c=None,**k): return {'type':'image','rect':[x,y,w,h],'src_bind':b,'tint':c or B,**k}
def lab(x,y,h,s,c=B,w=0,**k):
    k={'text':'',**k}
    if w: k={'fit_text':True,'wrap_width':w,'text_min_scale':3,'max_lines':1,**k}
    return {'type':'label','rect':[x,y,w,h],'text_scale':s,'color':c,'text_center_h':h,**k}
def box(x,y,w,h,c,**k): return {'type':'image','rect':[x,y,w,h],'src':FILL,'tint':c,**k}
def card(x,y,w,h,c,**k): return {'type':'image','rect':[x-12,y-12,w+24,h+24],'src':f'module:p4g:card/{w}x{h}','tint':c,**k}
DK='#FF54545E'
def bg(n): return {'type':'image','rect':[0,0,1240,1080],'src':f'module:p4g:bg/{n}','tint':B}
def zemin(on,taban,serit=None):
    """The game menu's backdrop: yellow gradient, swaying coloured stripes, an equaliser standing on 'taban'; 'on' = shaded black areas on top."""
    W=[bg('menu')]
    if serit is not None: W.append({'type':'image','rect':[serit,0,256,1080],'src':'module:p4g:lines','tint':B,'x_bind':'sway'})
    for t in taban: W+=[{'type':'image','rect':[i*104-2,t-259,100,259],'src_bind':f'eq.{i}','tint':B} for i in range(12)]
    return W+([{**bg(on),'src':'module:p4g:fg/'+on}] if on else [])
def nav(on):
    W=[]
    for i,t in enumerate(('Today','Weather','Persona')):
        x=i*413
        if i==on: W+=[box(x+60,1048,293,6,Y)]
        W+=[lab(x+206,970,80,7,Y if i==on else B,text=t,align='center'),box(x,965,413,100,'#00000000',on_tap=f'page.{i+1}')]
    return W
def icons(x,y,i,c=B,**k): return {'type':'image','rect':[x,y,56,56],'src_bind':i,'tint':c,**k}
def press(x,y,w,h,t,on,act): return [card(x,y,w,h,DK,need_bind=on),lab(x+w//2,y,h,6,Y,text=t,align='center',need_bind=on),box(x,y,w,h,'#00000000',need_bind=on,on_tap=act)]
home=[*zemin('home',[965],590),pic(60,105,580,110,'date'),pic(670,152,150,64,'wday',Y),pic(70,268,420,120,'slot'),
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
per=[*zemin('page',[150],930),lab(60,30,80,9,K,text='Persona')]
rp=dict(repeat=12,repeat_dy=62)
liste=[{**card(50,192,560,58,Y,need_bind='per.{i}.picked'),**rp},
 {**lab(70,192,58,6,K,360,bind_text='per.{i}.name',need_bind='per.{i}.picked'),**rp},
 {**lab(70,192,58,6,B,360,bind_text='per.{i}.name',need_bind='per.{i}.on',hide_bind='per.{i}.picked',hide_eq=1),**rp},
 {**lab(590,192,58,5,K,bind_text='per.{i}.lv',need_bind='per.{i}.picked',align='right'),**rp},
 {**lab(590,192,58,5,DIM,bind_text='per.{i}.lv',need_bind='per.{i}.on',hide_bind='per.{i}.picked',hide_eq=1,align='right'),**rp},
 {**box(38,192,8,58,OR,need_bind='per.{i}.used'),**rp},
 {**box(50,192,560,58,'#00000000',on_tap='persona',payload='{i}',need_bind='per.{i}.on'),**rp}]
per+=liste
rk=dict(repeat=8,repeat_dy=92)
per+=[{**icons(650,196,'sk.{i}.icon',Y,need_bind='sk.{i}.on'),**rk},{**lab(724,196,56,6,B,300,bind_text='sk.{i}.name',need_bind='sk.{i}.on'),**rk},
 {**lab(1200,196,56,5,OR,bind_text='sk.{i}.cost',need_bind='sk.{i}.on',align='right'),**rk}]+nav(2)
fight=[*zemin('battle',[215,1080]),{**bg(''),'src':'module:p4g:fg/orders','need_bind':'mode.on'},lab(40,12,44,6,K,text='Turn order')]
sira=[]
for i in range(6):
    x=30+i*199; w=187; n=f'turn.{i}'
    if i==0: sira.append(card(x-6,58,w+12,134,RED,need_bind=n+'.on'))
    sira+=[card(x,64,w,122,DK,need_bind=n+'.on'),box(x,64,w,8,Y,need_bind=n+'.ally'),box(x,64,w,8,RED,need_bind=n+'.enemy'),
     {**lab(x+w//2,76,72,4,B,bind_text=n+'.name',need_bind=n+'.on',align='center'),'wrap_width':w-12,'max_lines':2,'line_gap':4},
     lab(x+w//2,150,34,4,Y if i==0 else DIM,text='NOW' if i==0 else str(i+1),align='center',need_bind=n+'.on')]
fight+=sira
COL=[545+k*97 for k in range(7)]
fight+=[lab(50,232,44,5,Y,text='Enemies')]+[spr(COL[k]-24,230,48,48,str(s),Y,'c') for k,s in enumerate((67,68,69,70,71,73,74))]
dus=[]
for i in range(5):
    y=288+i*53
    dus+=[lab(50,y,50,5,B,275,bind_text=f'en.{i}.name',need_bind=f'en.{i}.on'),lab(396,y,50,4,B,bind_text=f'en.{i}.stages',need_bind=f'en.{i}.on',align='right',color_markup=True),
     box(403,y+6,97,38,'#FF46E6F0',need_bind=f'en.{i}.down'),lab(451,y+6,38,4,K,text='DOWN',align='center',need_bind=f'en.{i}.down')]
    for k in range(7):
        a=f'en.{i}.a.{k}'; wk=f'en.{i}.wk.{k}'
        dus+=[box(COL[k]-38,y+2,76,46,OR,need_bind=wk),lab(COL[k],y,50,5,K,bind_text=a,need_bind=wk,align='center'),
                lab(COL[k],y,50,5,B,bind_text=a,need_bind=f'en.{i}.on',hide_bind=wk,hide_eq=1,align='center')]
    dus+=[{'type':'rect','rect':[40,y,1160,50],'color':Y,'frame':4,'need_bind':f'en.{i}.sel'},
            box(40,y,1160,50,'#00000000',need_bind='mode.target',on_tap='target.'+str(i))]
fight+=dus
fight+=[lab(40,576,56,7,K,560,bind_text='act.title',need_bind='mode.on',hide_bind='mode.help',hide_eq=1),lab(40,576,56,6,K,920,bind_text='act.help',need_bind='mode.help'),lab(40,576,56,7,K,560,bind_text='act.aim',need_bind='mode.target'),
 *press(980,582,230,62,'Back','mode.back','back')]
# the game's own order, from Attack on and down each column, so that Down moves down here too
kom=[[],[]]; dgs=[[],[]]; yet=[[],[]]
for j,(c,t) in enumerate(((3,'Attack'),(4,'Skill'),(5,'Persona'),(6,'Item'),(7,'Escape'),(0,'Analysis'),(1,'Tactics'),(2,'Guard'))):
    x=40+(j//4)*600; y=678+(j%4)*98; n=f'cmd.{c}'
    kom[j//4]+=[card(x,y,570,86,Y,need_bind=n+'.on'),card(x,y,570,86,'#FFFF8A1E',need_bind=n+'.sel'),lab(x+285,y,86,8,K,text=t,align='center',need_bind=n+'.on'),
            *([box(x,y,570,86,'#A01A1A1A',need_bind='cmd.alone')] if c==1 else []),box(x,y,570,86,'#00000000',need_bind=n+'.on',on_tap=f'command.{c}')]
for i in range(12):
    x=40+(i//6)*600; y=672+(i%6)*67; n=f'sw.{i}'
    dgs[i//6]+=[card(x,y,570,58,DK,need_bind=n+'.on'),card(x,y,570,58,'#FFA88C00',need_bind=n+'.sel'),box(x,y,8,60,OR,need_bind=n+'.used'),
            lab(x+24,y,60,6,B,390,bind_text=n+'.name',need_bind=n+'.on'),lab(x+556,y,60,5,Y,bind_text=n+'.lv',need_bind=n+'.on',align='right'),
            box(x,y,570,60,'#00000000',need_bind=n+'.on',on_tap=f'switch.{i}')]
for i in range(8):
    x=40+(i//4)*600; y=678+(i%4)*98; n=f'atk.{i}'
    yet[i//4]+=[card(x,y,570,86,DK,need_bind=n+'.on'),card(x,y,570,86,'#FFE66A00',need_bind=n+'.best'),
     icons(x+14,y+15,n+'.icon',Y,need_bind=n+'.on',hide_bind=n+'.best',hide_eq=1),icons(x+14,y+15,n+'.icon',Y,need_bind=n+'.best'),lab(x+84,y,86,6,B,285,bind_text=n+'.name',need_bind=n+'.on'),
     lab(x+556,y,86,5,B,bind_text=n+'.cost',need_bind=n+'.on',hide_bind=n+'.best',hide_eq=1,align='right'),
     lab(x+556,y+4,42,5,Y,text='WEAK!',need_bind=n+'.best',align='right'),lab(x+556,y+44,38,4,B,bind_text=n+'.cost',need_bind=n+'.best',align='right'),
     box(x,y,570,86,'#A01A1A1A',need_bind=n+'.poor'),box(x,y,570,86,'#A01A1A1A',need_bind=n+'.bad'),
     {'type':'rect','rect':[x,y,570,86],'color':Y,'frame':5,'need_bind':n+'.sel'},box(x,y,570,86,'#00000000',need_bind=n+'.on',on_tap=f'attack.{i}')]
def belir(W,b,ms=150): return [{**w,'anim':{'group':b,'bind':b,'from':'fade','ms':ms,'easing':'linear','box':[24,654,1192,426]}} for w in W]
for b,L in(('list.ring',kom),('list.stock',dgs),('list.skills',yet)): fight+=belir(L[0]+L[1],b)
bas=len(fight); re=dict(repeat=64,repeat_dy=80,scroll='item')
fight+=[{**card(52,668,1120,66,DK,need_bind='item.{i}.on'),**re},{**card(52,668,1120,66,Y,need_bind='item.{i}.sel'),**re},
 {**spr(70,673,56,56,'63',a='c',need_bind='item.{i}.icon',hide_bind='item.{i}.sel',hide_eq=1),**re},{**spr(70,673,56,56,'63',K,'c',need_bind='item.{i}.mark'),**re}]
for c,g in((B,dict(need_bind='item.{i}.on',hide_bind='item.{i}.sel',hide_eq=1)),(K,dict(need_bind='item.{i}.sel'))):
    fight+=[{**lab(144,668,66,7,c,560,bind_text='item.{i}.name',**g),**re},{**lab(1150,668,66,7,c,bind_text='item.{i}.count',align='right',**g),**re}]
fight+=[{**box(52,660,1120,80,'#00000000',need_bind='item.{i}.on',on_tap='row',payload='{i}'),**re}]
fight[bas:]=belir(fight[bas:],'list.rows'); bas=len(fight)
for i in range(4):
    x=40+(i%2)*600; y=690+(i//2)*180; n=f'ally.{i}'
    fight+=[card(x,y,570,150,DK,need_bind=n+'.on'),card(x,y,570,150,Y,need_bind=n+'.sel')]
    for c1,c2,c3,g in((B,OR,GR,dict(need_bind=n+'.on',hide_bind=n+'.sel',hide_eq=1)),(K,K,K,dict(need_bind=n+'.sel'))):
        fight+=[lab(x+30,y+12,70,8,c1,500,bind_text=n+'.name',**g),lab(x+30,y+86,50,6,c2,bind_text=n+'.hp',**g),lab(x+370,y+86,50,6,c3,bind_text=n+'.sp',**g)]
    fight+=[box(x,y,570,150,'#00000000',need_bind=n+'.on',on_tap=f'ally.{i}')]
fight[bas:]=belir(fight[bas:],'list.party')
MX,MY=60,158
def mark(n,x,y,s,**k): return {'type':'image','rect':[x,y,s,s],'src':f'module:p4g:mark/{n}','tint':B,**k}
harita=[*zemin('page',[150],930),lab(60,30,80,9,K,1120,bind_text='place'),
 {'type':'image','rect':[MX,MY,560,792],'src_bind':'map','tint':B},
 *[mark(6,MX-28,MY-28,56,need_bind=f'foe.{i}.on',x_bind=f'foe.{i}.x',y_bind=f'foe.{i}.y') for i in range(15)],
 mark(5,MX-36,MY-36,72,x_bind='me.x',y_bind='me.y',rotate_bind='me.turn'),
 pic(660,190,330,63,'date'),pic(1000,196,120,51,'wday',Y),pic(655,270,315,90,'slot'),pic(1010,256,110,110,'weather'),
 spr(660,400,110,60,'305',Y),pic(800,390,150,76,'lv'),
 spr(660,490,120,62,'301',OR),pic(800,484,290,76,'hp'),
 spr(660,580,115,62,'302',GR),pic(800,574,280,76,'sp'),
 mark(6,664,690,60),lab(750,690,60,6,B,text='Shadow'),mark(7,664,770,60),lab(750,770,60,6,B,text='Treasure'),mark(4,664,850,60),lab(750,850,60,6,B,text='Stairs'),
 *[dict(w,text='Map') if w.get('text')=='Today' else w for w in nav(0)]]
# scenes outside of play: title menu, film, loading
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
film=[bg('film'),pic(300,150,640,640,'static')]
load=[*zemin('load',[885]),pic(300,-10,640,640,'static'),pic(0,618,300,300,'runner',x_bind='run.x',y_bind='run.y'),
 spr(440,930,360,100,'2099',Y,'c')]
say=dict(bind_text='say.{i}',repeat=3)
# conversations and choices share one layout: the portrait where the game has it (520,32 of 960x544, twice the size here); the window is at the top, next to the scene, and the portrait stands under it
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
kamp=[*zemin(None,[1080],930)]
for i in range(8):
    y=46+i*124; n=f'camp.{i}'
    kamp+=[pic(120,y+18,700,96,n+'.small',need_bind=n+'.on'),pic(96,y+2,900,138,n+'.large',need_bind=n+'.sel'),box(60,y,1120,120,'#00000000',on_tap=n)]
idle=[*zemin('idle',[1080],70),star(0,1080,200,220),star(1,1090,900,170),star(2,450,150,100),pic(300,200,640,640,'static')] # settings, saves, name entry: the menu stays on the top screen
start=[*idle,tus(0,0,1240,1080,'a')]
cal=[bg('calendar'),pic(45,40,270,80,'cal.slot'),pic(80,170,200,54,'cal.wday',K),pic(60,240,240,110,'cal.day',K),pic(80,390,200,200,'cal.sky'),
 pic(40,640,280,330,'cal.month'),pic(60,985,240,50,'cal.year',K),box(350,130,124,155,'#FFFFE600',x_bind='cal.x',y_bind='cal.y')]
for c in range(7):
    renk={0:'#FFB45A5A',6:'#FF5A7D96'}.get(c,'#FF8C8C8C'); x=350+c*124; ry=dict(repeat=6,repeat_dy=155); p=f'cal.{c}.{{i}}'
    cal+=[spr(x+17,70,90,34,str(170+c),renk,'c'),{**pic(x+4,146,116,36,p+'.num',renk,need_bind=p+'.on',hide_bind=p+'.now',hide_eq=1),**ry},{**pic(x+4,146,116,36,p+'.num',K,need_bind=p+'.now'),**ry},
          {**pic(x+22,196,80,80,p+'.sky',need_bind=p+'.on'),**ry}]
wait=[*load,
 lab(620,1030,40,4,B,bind_text='module_error_message',need_bind='module_error',align='center')]
pages=[('wait',wait),('home',home),('forecast',fc),('persona',per),('battle',fight),('choice',choose),('map',harita),('title',title),('start',start),('film',film),('loading',load),('camp',kamp),('talk',talk),('idle',idle),('calendar',cal)]
# 60 Hz: the runtime draws every sample only while a group slides, so an invisible 1 px group never arrives
for _,W in pages: W.append(box(0,0,1,1,'#01000000',anim={'group':'hz','bind':'hz','from':'fade','ms':5000,'easing':'linear','box':[0,0,1,1]}))
# the closing circle stands on every page as an invisible dot: Eden Duo drops pictures not drawn for long, and it cannot wait for its
for _,W in pages: W+=[{'type':'image','rect':[0,0,1,1],'src':f'module:p4g:{k}','tint':'#01FFFFFF'} for k in('iris',*(f'say/{i}' for i in(*range(10),*range(11,18))),*(f'next/{i}' for i in range(9)))]
# the game's fade, over everything: flat, a sliding curtain, a closing circle
KB=dict(tint_bind='fade.white',tint_colors=['#FF000000','#FFFFFFFF'])
KAR=[box(0,0,1240,1080,'#00000000',need_bind='fade.flat',tint_bind='fade.level',tint_colors=[f'#{i*255//32:02X}{c}' for c in('000000','FFFFFF') for i in range(33)]),
 box(0,0,1240,1080,'#FF000000',need_bind='fade.wipe',x_bind='fade.at',**KB),
 # the circle is centred on the top screen, 784 px above this one: the picture is its lower part, boxes fill the rest
 {'type':'image','rect':[-330,-52,1900,468],'pivot':[950,-732],'src':'module:p4g:iris','tint':'#FF000000','need_bind':'fade.iris','scale_bind':'fade.size',**KB},
 box(0,-785,1240,1900,'#FF000000',need_bind='fade.iris',y_bind='fade.edge',**KB)]
# the static of a skipped scene: grain, two fixed and four rolling bands (the game's 544 lines are 1080 here)
def kar(src,r,a,**k): return {'type':'image','rect':r,'src':'module:p4g:static/'+src,'tint':'#00FFFFFF','need_bind':'skip.on','tint_bind':'skip.level','tint_colors':[f'#{int(a*i/10):02X}FFFFFF' for i in range(11)],**k}
KASET=[kar('grain',[-256,-256,1752,1592],255,fill='tile',x_bind='skip.x',y_bind='skip.y'),*[kar('band',[-256,y,1752,117],255,x_bind='skip.x') for y in(-30,995)],
 *[kar('band',[-256,0,1752,117],140,x_bind='skip.x',y_bind=f'skip.{i}') for i in range(4)]]
for _,W in pages: W+=KAR+KASET # the static is above the curtain in the game too
# every key the module publishes, collected from what the widgets read
binds=set()
def topla(w):
    n=w.get('repeat',0)
    for k in('bind','bind_text','src_bind','need_bind','hide_bind','x_bind','y_bind','rotate_bind','scale_bind','tint_bind'):
        v=w.get(k)
        if v and not v.startswith('module_error'): binds.update(v.replace('{i}',str(i)) for i in range(n)) if '{i}' in v else binds.add(v)
for _,W in pages: [topla(w) for w in W]
BTN={'a':'A','b':'B','x':'X','y':'Y'}
SCROLL={'forecast':(DAY,[40,222,1160,700],'day.count',108),'choice':('choice',[0,384,720,660],'opt.count',110,'opt.at'),'battle':('item',[40,660,1160,400],'item.count',80,'item.at')}
assert not [w for _,W in pages for w in W if w['type'] in('label','value','button') and any(k in w for k in('tint','tint_bind','scale_bind'))] # min_runtime 22 ignores them
M={'format':1,'title_id':'010062B01525C000','name':'Persona 4 Golden Dual','min_runtime':22,'requires_module':True,'poll_hz':60,
 'canvas_w':1240,'canvas_h':1080,'background':Y,'font':'file:p4g_font.txt','font_atlas':'module:p4g_font',
 'module':{'abi':1,'build_ids':['66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24],'libraries':{}},
 'load_plan':'guest/66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24+'/load-plan.json',
 'module_outputs':sorted(binds|{'ui.page','hz','day.count','per.count','opt.count','opt.at','item.count','item.at','drv.pending',*('drv.'+b for b in BTN)}),
 'actions':{**{f'page.{i}':{'kind':'module','action':'page','argument':i} for i in(1,2,3)},'persona':{'kind':'module','action':'persona','argument':'$payload'},
  'choice':{'kind':'module','action':'choice','argument':'$payload'},'row':{'kind':'module','action':'row','argument':'$payload'},'back':{'kind':'module','action':'back'},
  **{f'{a}.{i}':{'kind':'module','action':a,'argument':i} for a,c in(('command',8),('attack',8),('switch',12),('target',5),('ally',4),('title',5),('key',len(KEYS)),('camp',8)) for i in range(c)},
  **{'press.'+b:{'kind':'button','button':v,'frames':5,'enabled_bind':'drv.'+b} for b,v in BTN.items()}},
 'enforce':[{'action':'press.'+b,'every_ms':1} for b in BTN],'enforce_gate':{'point':'drv.pending','max':1},
 'haptics':{'enabled':True,'respect_system':True,'tap':'click'},
 'pages':[{'id':n,'title':n.upper(),'widgets':W,**({'scrolls':[{'id':SCROLL[n][0],'rect':SCROLL[n][1],'count_bind':SCROLL[n][2],**({'follow_bind':SCROLL[n][4]} if len(SCROLL[n])>4 else {}),'row_h':SCROLL[n][3],'bar':Y,'bar_track':'#33FFFFFF','bar_w':8}]} if n in SCROLL else {})} for n,W in pages],
 'page_binds':[{'point':'ui.page','equals':i,'when_equal':{'page':n,**({'transition':'fade','duration_ms':130} if n not in('battle','choice') else {})}} for i,(n,_) in enumerate(pages)]}
json.dump(M,open(G+'manifest.json','w'),indent=1); open(G+'p4g_font.txt','w').write('P4GFONT\n')
