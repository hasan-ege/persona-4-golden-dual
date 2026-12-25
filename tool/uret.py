"""P4G companion manifest'i (1240x1080). Gorseller ve font calisirken oyundan okunur; pakette yok."""
import json,os,re
G='eden-duo-companions/packages/Persona4Golden/dualscreen/'
Y,K,B='#FFFFD800','#FF1A1A1A','#FFFFFFFF'
OR,GR,RED,DIM='#FFFF9628','#FF5ADC78','#FFFF5A3C','#FF8C8C8C'
FILL='module:p4g:fill'
def spr(x,y,w,h,ids,c=None,a='l',**k): return {'type':'image','rect':[x,y,w,h],'src':f'module:p4g:row/{w}x{h}/{a}/{ids}','tint':c or B,**k}
def pic(x,y,w,h,b,c=None,**k): return {'type':'image','rect':[x,y,w,h],'src_bind':b,'tint':c or B,**k}
def lab(x,y,h,s,c=B,w=0,**k):
    k={'text':'',**k}
    if w: k.update(fit_text=True,wrap_width=w,text_min_scale=3,max_lines=1)
    return {'type':'label','rect':[x,y,w,h],'text_scale':s,'color':c,'text_center_h':h,**k}
def box(x,y,w,h,c,**k): return {'type':'image','rect':[x,y,w,h],'src':FILL,'tint':c,**k}
def bg(n): return {'type':'image','rect':[0,0,1240,1080],'src':f'module:p4g:bg/{n}','tint':B}
def nav(on):
    W=[]
    for i,t in enumerate(('Today','Weather','Persona')):
        x=i*413
        if i==on: W.append(box(x+60,1048,293,6,Y))
        W+=[lab(x+206,970,80,7,Y if i==on else B,text=t,align='center'),box(x,965,413,100,'#00000000',on_tap=f'page.{i+1}')]
    return W
def icons(x,y,i,c=B,**k): return {'type':'image','rect':[x,y,56,56],'src_bind':i,'tint':c,**k}
def press(x,y,w,h,t,on,act): return [box(x,y,w,h,K,need_bind=on),lab(x+w//2,y,h,6,Y,text=t,align='center',need_bind=on),box(x,y,w,h,'#00000000',need_bind=on,on_tap=act)]
home=[bg('home'),
 pic(60,105,580,110,'date'),pic(670,152,150,64,'wday',Y),pic(70,268,420,120,'slot'),
 spr(985,60,190,190,'259',a='c'),pic(1005,80,150,150,'weather'),
 lab(1080,268,56,7,K,bind_text='weather.name',align='center'),
 spr(50,535,110,60,'305',Y),pic(175,526,150,76,'lv'),
 spr(365,532,120,62,'301',OR),pic(500,526,290,76,'hp'),
 spr(810,532,115,62,'302',GR),pic(935,526,280,76,'sp'),
 box(0,866,640,84,K,need_bind='place.on'),lab(320,866,84,7,B,590,bind_text='place',need_bind='place.on',align='center'),
 spr(600,750,70,80,'1'),pic(690,765,500,70,'money'),*nav(0)]
DAY='forecast'
rep=dict(repeat=14,repeat_dy=108,scroll=DAY)
fc=[bg('page'),lab(60,30,80,9,K,text='Weather forecast'),
 lab(690,170,40,5,Y,text='Morning',align='center'),lab(1000,170,40,5,Y,text='Rest of the day',align='center'),
 {**pic(70,254,190,44,'day.{i}.date'),**rep},
 {**pic(280,256,100,40,'day.{i}.wday',B,hide_bind='day.{i}.sunday',hide_eq=1),**rep},
 {**pic(280,256,100,40,'day.{i}.wday',RED),'need_bind':'day.{i}.sunday',**rep}]
for x,p in((560,'am'),(870,'pm')):
    fc+=[{**pic(x,234,84,84,'day.{i}.'+p),**rep},{**lab(x+100,248,56,6,B,bind_text='day.{i}.'+p+'.name'),**rep}]
fc+=[{**box(60,330,1120,2,'#40FFFFFF',need_bind='day.{i}.on'),**rep},*nav(1)]
per=[bg('page'),lab(60,30,80,9,K,text='Persona')]
rp=dict(repeat=12,repeat_dy=62)
per+=[{**box(50,192,560,58,Y,need_bind='per.{i}.picked'),**rp},
 {**lab(70,192,58,6,K,360,bind_text='per.{i}.name',need_bind='per.{i}.picked'),**rp},
 {**lab(70,192,58,6,B,360,bind_text='per.{i}.name',need_bind='per.{i}.on',hide_bind='per.{i}.picked',hide_eq=1),**rp},
 {**lab(590,192,58,5,K,bind_text='per.{i}.lv',need_bind='per.{i}.picked',align='right'),**rp},
 {**lab(590,192,58,5,DIM,bind_text='per.{i}.lv',need_bind='per.{i}.on',hide_bind='per.{i}.picked',hide_eq=1,align='right'),**rp},
 {**box(38,192,8,58,OR,need_bind='per.{i}.used'),**rp},
 {**box(50,192,560,58,'#00000000',on_tap='persona',payload='{i}',need_bind='per.{i}.on'),**rp}]
rk=dict(repeat=8,repeat_dy=92)
per+=[{**icons(650,196,'sk.{i}.icon',Y,need_bind='sk.{i}.on'),**rk},{**lab(724,196,56,6,B,300,bind_text='sk.{i}.name',need_bind='sk.{i}.on'),**rk},
 {**lab(1200,196,56,5,OR,bind_text='sk.{i}.cost',need_bind='sk.{i}.on',align='right'),**rk},*nav(2)]
fight=[bg('battle'),lab(40,12,44,6,K,text='Turn order')]
for i in range(6):
    x=30+i*199; w=187; n=f'turn.{i}'
    if i==0: fight.append(box(x-6,58,w+12,134,RED,need_bind=n+'.on'))
    fight+=[box(x,64,w,122,K,need_bind=n+'.on'),box(x,64,w,8,Y,need_bind=n+'.ally'),box(x,64,w,8,RED,need_bind=n+'.enemy'),
     {**lab(x+w//2,76,72,4,B,bind_text=n+'.name',need_bind=n+'.on',align='center'),'wrap_width':w-12,'max_lines':2,'line_gap':4},
     lab(x+w//2,150,34,4,Y if i==0 else DIM,text='NOW' if i==0 else str(i+1),align='center',need_bind=n+'.on')]
COL=[545+k*97 for k in range(7)]
fight+=[lab(50,232,44,5,Y,text='Enemies')]+[spr(COL[k]-24,230,48,48,str(s),Y,'c') for k,s in enumerate((67,68,69,70,71,73,74))]
for i in range(5):
    y=288+i*53
    fight.append(lab(50,y,50,5,B,430,bind_text=f'en.{i}.name',need_bind=f'en.{i}.on'))
    for k in range(7):
        a=f'en.{i}.a.{k}'; wk=f'en.{i}.wk.{k}'
        fight+=[box(COL[k]-38,y+2,76,46,OR,need_bind=wk),lab(COL[k],y,50,5,K,bind_text=a,need_bind=wk,align='center'),
                lab(COL[k],y,50,5,B,bind_text=a,need_bind=f'en.{i}.on',hide_bind=wk,hide_eq=1,align='center')]
    fight+=[{'type':'rect','rect':[40,y,1160,50],'color':Y,'frame':4,'need_bind':f'en.{i}.sel'},
            box(40,y,1160,50,'#00000000',need_bind='mode.target',on_tap='target.'+str(i))]
fight+=[lab(40,576,56,7,K,560,bind_text='act.title'),lab(780,576,56,5,K,text='Tap an enemy',align='center',need_bind='mode.target'),
 lab(620,820,80,7,B,text='Choose on the top screen',align='center',need_bind='mode.other'),
 *press(980,582,230,62,'Back','mode.back','back'),*press(720,582,230,62,'Rush','mode.rush','rush')]
# cemberin sirasi oyunda yukaridan asagi; burada en cok kullanilanlar ustte
for j,(c,t) in enumerate(((3,'Attack'),(4,'Skill'),(5,'Persona'),(6,'Item'),(2,'Guard'),(1,'Tactics'),(0,'Analysis'),(7,'Escape'))):
    x=40+(j%2)*600; y=678+(j//2)*98; n=f'cmd.{c}'
    fight+=[box(x,y,570,86,Y,need_bind=n+'.on'),box(x,y,570,86,OR,need_bind=n+'.sel'),lab(x+285,y,86,8,K,text=t,align='center',need_bind=n+'.on'),
            box(x,y,570,86,'#00000000',need_bind=n+'.on',on_tap=f'command.{c}')]
for i in range(12):
    x=40+(i//6)*600; y=672+(i%6)*67; n=f'sw.{i}'
    fight+=[box(x,y,570,60,'#FF333333',need_bind=n+'.on'),box(x,y,570,60,'#FF8A7400',need_bind=n+'.sel'),box(x,y,8,60,OR,need_bind=n+'.used'),
            lab(x+24,y,60,6,B,390,bind_text=n+'.name',need_bind=n+'.on'),lab(x+556,y,60,5,Y,bind_text=n+'.lv',need_bind=n+'.on',align='right'),
            box(x,y,570,60,'#00000000',need_bind=n+'.on',on_tap=f'switch.{i}')]
for i in range(8):
    x=40+(i%2)*600; y=678+(i//2)*98; n=f'atk.{i}'
    fight+=[box(x,y,570,86,'#FF333333',need_bind=n+'.on'),box(x,y,570,86,'#FFC85A00',need_bind=n+'.best'),
     icons(x+14,y+15,n+'.icon',Y,need_bind=n+'.on'),lab(x+84,y,86,6,B,285,bind_text=n+'.name',need_bind=n+'.on'),
     lab(x+556,y,86,5,B,bind_text=n+'.cost',need_bind=n+'.on',hide_bind=n+'.best',hide_eq=1,align='right'),
     lab(x+556,y+4,42,5,Y,text='WEAK!',need_bind=n+'.best',align='right'),lab(x+556,y+44,38,4,B,bind_text=n+'.cost',need_bind=n+'.best',align='right'),
     box(x,y,570,86,'#A01A1A1A',need_bind=n+'.poor'),box(x,y,570,86,'#A01A1A1A',need_bind=n+'.bad'),
     {'type':'rect','rect':[x,y,570,86],'color':Y,'frame':5,'need_bind':n+'.sel'},box(x,y,570,86,'#00000000',need_bind=n+'.on',on_tap=f'attack.{i}')]
ro=dict(repeat=32,repeat_dy=104,scroll='choice')
choose=[bg('page'),lab(60,30,80,9,K,text='What will you do?'),
 {**box(60,176,1120,92,'#FF333333',need_bind='opt.{i}.on'),**ro},{**box(60,176,1120,92,Y,need_bind='opt.{i}.sel'),**ro},
 {**lab(100,176,92,7,B,1040,bind_text='opt.{i}.text',need_bind='opt.{i}.on',hide_bind='opt.{i}.sel',hide_eq=1),**ro},
 {**lab(100,176,92,7,K,1040,bind_text='opt.{i}.text',need_bind='opt.{i}.sel'),**ro},
 {**box(60,176,1120,92,'#00000000',need_bind='opt.{i}.on',on_tap='choice',payload='{i}'),**ro}]
MX,MY=60,158
def mark(n,x,y,s,**k): return {'type':'image','rect':[x,y,s,s],'src':f'module:p4g:mark/{n}','tint':B,**k}
harita=[bg('page'),lab(60,30,80,9,K,1120,bind_text='place'),
 {'type':'image','rect':[MX,MY,560,792],'src_bind':'map','tint':B},
 *[mark(6,MX-28,MY-28,56,need_bind=f'foe.{i}.on',x_bind=f'foe.{i}.x',y_bind=f'foe.{i}.y') for i in range(15)],
 mark(5,MX-36,MY-36,72,x_bind='me.x',y_bind='me.y',rotate_bind='me.turn'),
 pic(660,190,330,63,'date'),pic(1000,196,120,51,'wday',Y),pic(655,270,315,90,'slot'),pic(1010,256,110,110,'weather'),
 spr(660,400,110,60,'305',Y),pic(800,390,150,76,'lv'),
 spr(660,490,120,62,'301',OR),pic(800,484,290,76,'hp'),
 spr(660,580,115,62,'302',GR),pic(800,574,280,76,'sp'),
 mark(6,664,690,60),lab(750,690,60,6,B,text='Shadow'),mark(7,664,770,60),lab(750,770,60,6,B,text='Treasure'),mark(4,664,850,60),lab(750,850,60,6,B,text='Stairs'),
 *[dict(w,text='Map') if w.get('text')=='Today' else w for w in nav(0)]]
wait=[bg('page'),lab(620,470,90,10,B,text='Load a save to begin',align='center'),
 lab(620,600,40,4,B,bind_text='module_error_message',need_bind='module_error',align='center')]
pages=[('wait',wait),('home',home),('forecast',fc),('persona',per),('battle',fight),('choice',choose),('map',harita)]
# modulun yazdigi butun anahtarlar, bilesenlerin okuduklarindan toplanir
binds=set()
def topla(w):
    n=w.get('repeat',0)
    for k in('bind','bind_text','src_bind','need_bind','hide_bind','x_bind','y_bind','rotate_bind'):
        v=w.get(k)
        if v and not v.startswith('module_error'): binds.update(v.replace('{i}',str(i)) for i in range(n)) if '{i}' in v else binds.add(v)
for _,W in pages: [topla(w) for w in W]
BTN={'a':'A','b':'B','x':'X','up':'DUp','down':'DDown','right':'DRight'}
SCROLL={'forecast':(DAY,[40,222,1160,700],'day.count',108),'choice':('choice',[40,164,1160,780],'opt.count',104)}
M={'format':1,'title_id':'010062B01525C000','name':'Persona 4 Golden live companion','min_runtime':22,'requires_module':True,'poll_hz':60,
 'canvas_w':1240,'canvas_h':1080,'background':Y,'font':'file:p4g_font.txt','font_atlas':'module:p4g_font',
 'module':{'abi':1,'build_ids':['66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24],'libraries':{}},
 'load_plan':'guest/66B2B6D53549A6364A43F69E282E3882F4D7028E'+'0'*24+'/load-plan.json',
 'module_outputs':sorted(binds|{'ui.page','day.count','per.count','opt.count','drv.pending',*('drv.'+b for b in BTN)}),
 'actions':{**{f'page.{i}':{'kind':'module','action':'page','argument':i} for i in(1,2,3)},'persona':{'kind':'module','action':'persona','argument':'$payload'},
  'choice':{'kind':'module','action':'choice','argument':'$payload'},'back':{'kind':'module','action':'back'},'rush':{'kind':'module','action':'rush'},
  **{f'{a}.{i}':{'kind':'module','action':a,'argument':i} for a,c in(('command',8),('attack',8),('switch',12),('target',5)) for i in range(c)},
  **{'press.'+b:{'kind':'button','button':v,'frames':5,'enabled_bind':'drv.'+b} for b,v in BTN.items()}},
 'enforce':[{'action':'press.'+b,'every_ms':1} for b in BTN],'enforce_gate':{'point':'drv.pending','max':1},
 'haptics':{'enabled':True,'respect_system':True,'tap':'click'},
 'pages':[{'id':n,'title':n.upper(),'widgets':W,**({'scrolls':[{'id':SCROLL[n][0],'rect':SCROLL[n][1],'count_bind':SCROLL[n][2],'row_h':SCROLL[n][3],'bar':Y,'bar_track':'#33FFFFFF','bar_w':8}]} if n in SCROLL else {})} for n,W in pages],
 'page_binds':[{'point':'ui.page','equals':i,'when_equal':{'page':n}} for i,(n,_) in enumerate(pages)]}
if os.environ.get('YAMASIZ'): del M['load_plan'] # yamali paket oyun acikken yenilenemiyor
json.dump(M,open(G+'manifest.json','w'),indent=1); open(G+'p4g_font.txt','w').write('P4GFONT\n')
eski=G+'66B2B6D53549A636.json'  # v0.1 adres dosyasi: artik modul okuyor
if os.path.exists(eski): os.remove(eski)
