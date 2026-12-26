# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The clips of README.md: a feature in the original game and in ours, side by side, with the same buttons in the same ticks.
    uv run mod/tests/film.py prepare         once, after `mod/play.sh saves` and `mod/play.sh states`: the saves of the unmodified game and a place with ore, a minute
    uv run mod/tests/film.py [scene ..]      a scene takes about a minute, six run at a time; without names: all
Writes docs/media/<scene>.webp and, to look at, build/film/<scene>.png with pictures out of it. The game stops at every tick (a breakpoint on its counter), so
nothing depends on the speed of the machine. First ours is filmed, then what was pressed is given to the original.
Weapons: the original ISO. The other scenes: our ISO with the original code written back (`patch`), and for `wind` ours with the wind switched off.
Set up through memory: ammunition, gauges, archdemon mode, what the spot of `gather` gives and that it lies at the feet of the hunter."""
import sys,asyncio,io,json,os,re,subprocess,time; from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools')); from drive import *
from PIL import Image,ImageDraw,ImageFont
FILM=ROOT/'build/film'; OUT=ROOT/'docs/media'; STATES=ROOT/'build/ppsspp-test/states'; ORIGINAL=ROOT/'Monster Hunter Freedom Unite.iso'; MOD=ROOT/'build/mhfu-mod.iso'
WAY={'up':(0,1),'down':(0,-1),'left':(-1,0),'right':(1,0)}; SIGN={'triangle':'△','circle':'○','cross':'✕','square':'□','rtrigger':'R','ltrigger':'L','select':'SELECT','padup':'D-pad ▲','paddown':'D-pad ▼'}
HERB,MUSHROOM=163,177
PAD={'padup':'up','paddown':'down'}

class Film:
    """steps the game tick by tick; keeps what is held in each tick and every second picture"""
    def __init__(s,g,new,folder): s.g,s.new,s.folder=g,new,folder; s.t=-1; s.on=set(); s.stick=(0,0); s.log=[]; s.filming=False; s.n=0
    async def start(s):
        s.x=await s.g.me(); s.gs=await s.g.u32(0x89CC438); s.at=s.gs+0x1C
        await s.g.ask('memory.breakpoint.add',address=s.at,size=4,enabled=True,log=False,read=False,write=True,change=False); await s.stopped()
    async def stopped(s):
        while json.loads(await asyncio.wait_for(s.g.ws.recv(),10)).get('event')!='cpu.stepping': pass
    async def end(s): await s.g.ask('memory.breakpoint.remove',address=s.at,size=4); await s.g.ws.send('{"event":"cpu.resume"}')
    async def tick(s,n=1):
        for _ in range(n):
            s.t+=1; await s.g.ws.send('{"event":"cpu.resume"}'); await s.stopped()
            r=await s.g.rd(s.x+0x90,0x298); s.frame,=struct.unpack_from('<f',r); s.legs,s.body=struct.unpack_from('<2H',r,0x294)
            if s.filming:
                s.log.append([sorted(s.on),list(s.stick)])
                if len(s.log)%2: await s.picture()
    async def picture(s):
        r=await s.g.ask('gpu.buffer.screenshot',type='uri'); i=Image.open(io.BytesIO(base64.b64decode(r['uri'].split(',',1)[1]))).convert('RGB').resize((960,544),Image.LANCZOS); i.save(s.folder/f'{s.n:04}.jpg',quality=95); s.n+=1
    async def set(s,on=None,stick=None):
        on=s.on if on is None else set(on); change={PAD.get(k,k):k in on for k in on^s.on}
        if change: await s.g.ask('input.buttons.send',buttons=change)
        if stick is not None and tuple(stick)!=s.stick: await s.g.stick(*stick); s.stick=tuple(stick)
        s.on=on
    async def play(s,words):
        """a+b: together, with up, down, left, right for the stick; ~1.5: held so many seconds; @60: at frame 60 of the motion, @1438/0: of that motion;
        +a, -a: hold it from now on, let go; =30: wait so many ticks; idle: until the hunter stands; - : nothing, only wait"""
        for w in words:
            if w[0]=='=': await s.tick(int(w[1:])); continue
            if w=='idle': await s.rest(after=4); continue
            w,_,at=w.partition('@'); w,_,hold=w.partition('~'); m,_,f=at.rpartition('/')
            for _ in range(200 if at else 0):
                if (not m or int(m) in (s.legs,s.body)) and int(f)<=s.frame<int(f)+16: break
                await s.tick()
            else:
                if at: print('      ',w,'never came to',at,'motion',s.legs,s.body,'frame',s.frame)
            if w=='-': continue
            if w[0] in '+-':
                k=w[1:]; way=WAY.get(k); await s.set(None if way else (s.on|{k} if w[0]=='+' else s.on-{k}),(way if w[0]=='+' else (0,0)) if way else None); await s.tick(2); continue
            keys=[k for k in w.split('+')]; way=next((WAY[k] for k in keys if k in WAY),None); keys={k for k in keys if k not in WAY}; before=s.on
            if way: await s.set(stick=way); await s.tick(2)
            await s.set(before|keys); await s.tick(max(3,round(float(hold or 0)*30))); await s.set(before); await s.tick(1)
            if way: await s.set(stick=(0,0))
            await s.tick(6)
    async def again(s,log):
        for on,stick in log: await s.set(on,stick); await s.tick()
        await s.set([],(0,0))
    async def rest(s,most=150,after=24):
        """until the hunter has stood for a while"""
        calm=0
        for _ in range(most):
            await s.tick(); calm=calm+1 if s.legs<1100 else 0
            if calm>=after: break
    async def wr(s,o,f,*v): await s.g.wr(s.x+o,struct.pack('<'+f,*v))

# ---- what is set up before the film: f.new says which game it is
async def bag(f,*items): await f.g.wr(f.gs+0x6AEA6,b''.join(struct.pack('<Hh',*i) for i in items).ljust(100,b'\0')); await f.g.wr(f.x+0x648,b'\0\0')
async def ready(f,draw=True):
    """the weapon in the hand, full stamina, the camera behind the hunter"""
    if draw: await f.set(['triangle']); await f.tick(3); await f.set([]); await f.tick(80)
    await f.set(['ltrigger']); await f.tick(3); await f.set([]); await f.tick(25); await f.wr(0x55A,'h',600)
async def gauge(f): await ready(f); await f.wr(0x1140,'h',100)
async def dual(f):
    await gauge(f)
    if f.new: await f.wr(0x7C4,'2B',1,0) # archdemon mode, which the original does not know
async def shells(f): await ready(f); await f.wr(0x67C,'B',5); await f.wr(0x672,'h',0)
async def gun(f):
    await bag(f,(0x5F,90),(0x61,60),(0x64,60)); await f.wr(0x686,'H',0); await ready(f)
    await f.set(['ltrigger']); await f.tick(12); await f.set(['ltrigger','triangle']); await f.tick(3); await f.set(['ltrigger']); await f.tick(18); await f.set([]); await f.tick(12); await f.set(['triangle']); await f.tick(3); await f.set([]); await f.tick(100)
async def thirsty(f): await bag(f,(7,10)); await ready(f,False); await f.wr(0x2E4,'h',40); await f.wr(0x41C,'h',40)
async def spot(f,kind,left):
    """what lies at the feet of the hunter: the first list of the area"""
    q=await f.g.u32(0x8A62C7C); base=await f.g.u32(q+0x50); table=await f.g.u32(q+0x60); offs=struct.unpack('<8I',await f.g.rd(table,32)); off=next(o for o in offs if 0<o<0x100000); await f.g.wr(table,struct.pack('<I',off)*8)
    p=await f.g.pos(); await f.g.wr(off+base,struct.pack('<4f4H',*p,300,1,left,kind,left)+struct.pack('<4f4H',-1,0,0,0,0,0,0,0)); return (await f.g.u32((await f.g.u32(0x8A5C464))+base+4))+base
async def herbs(f): await ready(f,False); await bag(f); drops=await spot(f,0,5); await f.g.wr(drops,struct.pack('<4H',60,HERB,40,MUSHROOM)+b'\xff\xff')
async def no_tools(f): await ready(f,False); await bag(f)
async def pickaxe(f): await ready(f,False); await bag(f,(0x91,10))
async def calm(f):
    if not f.new: await f.g.wr(ours('wind_calm'),struct.pack('<I',1))
async def nothing(f): await ready(f,False)

W=lambda name: (ROOT/f'build/saves/{name}.ppst',FILM/f'saves/{name}.ppst'); one=lambda p: (p,p)
# scene: (states of ours and of the original, set up, buttons)
SCENES={
 'drink':(one(STATES/'quest.ppst'),thirsty,('+up','=8','square','=95','-up')),
 'tools':(one(FILM/'ore.ppst'),no_tools,('=20','circle','=75')),
 'mining':(one(FILM/'ore.ppst'),pickaxe,('=8',*['circle','=1']*18)),
 'gather':(one(STATES/'quest.ppst'),herbs,('=20',*['circle','=38']*4)),
 'camera':(one(STATES/'quest.ppst'),nothing,('=8','+padup','=50','-padup','=12','+paddown','=80','-paddown','=16')),
 'wind':(one(STATES/'axe_village.ppst'),calm,('=150',)),
 'great':(W('great'),ready,('triangle','triangle@60','-@8','up+triangle~2.5@60')),
 'long':(W('long'),gauge,('rtrigger','rtrigger@48','rtrigger@36','rtrigger@112')),
 'sword':(W('sword'),ready,('triangle+circle','triangle@30','-@16','triangle@20')),
 'dual':(W('dual'),dual,('triangle','triangle+circle@36')),
 'hammer':(W('hammer'),ready,('circle','rtrigger~1.8@56','triangle@56')),
 'horn':(W('horn'),ready,('triangle','triangle@70','-@10','rtrigger@80','-@110','rtrigger@68')),
 'lance':(W('lance'),ready,('triangle+circle','idle','+rtrigger','=24','+up','triangle','triangle@1449/34','triangle@1450/36','-up','-rtrigger')),
 'gunlance':(W('gunlance'),shells,('circle','circle@40','triangle@50','circle@96')),
 'bow':(W('bow'),ready,('+triangle','circle@1505/122','-triangle')),
 'lightbow':(W('lightbow'),gun,('circle','cross@24','-@8','cross@30')),
 'heavybow':(W('heavybow'),gun,('triangle+circle','circle@1438/0','=14','circle~3')),
 'axe':((ROOT/'build/saves/axe.ppst',None),gauge,('triangle','circle@82','idle','rtrigger','idle','triangle','triangle@60','idle','triangle+circle','triangle@84',*['triangle']*16)),
}
OTHER={'mining':{'circle':'square'}} # what does the same in the original
CROP={'wind':(0,60,560,377)}
def emulator(name,iso,state):
    """a small window with a profile of its own, so that several can run; returns pid and port"""
    profile=f'ppsspp-film-{name}'; home=ROOT/'build'/profile
    if not home.exists():
        home.mkdir(); subprocess.run(['cp','-Rp',str(ROOT/'build/ppsspp-test/.config'),str(home)],check=True); ini=home/'.config/ppsspp/PSP/SYSTEM/ppsspp.ini'; t=ini.read_text()
        for k,v in (('InternalResolution',2),('WindowWidth',480),('WindowHeight',272)): t=re.sub(rf'^{k} = .*',f'{k} = {v}',t,flags=re.M)
        ini.write_text(t)
    return subprocess.run(['mod/ppsspp-test.sh',str(iso),str(state)],cwd=ROOT,env={**os.environ,'PROFILE':profile},capture_output=True,text=True,check=True).stdout.split()
async def close(pid): subprocess.run(['kill',pid]); await asyncio.sleep(1.5); subprocess.run(['kill','-9',pid],stderr=subprocess.DEVNULL)
async def prepare():
    (FILM/'saves').mkdir(parents=True,exist_ok=True)
    async def script(name,iso,state,*args):
        pid,port=emulator(name,iso,state); await asyncio.sleep(2)
        try: q=await asyncio.create_subprocess_exec(*[a.replace('PORT',port) for a in args],cwd=ROOT); return await asyncio.wait_for(q.wait(),100)
        finally: await close(pid)
    old=[script(f'p{k}',ORIGINAL,STATES/'school.ppst','uv','run','-q','mod/tests/make_saves.py','PORT',str(FILM/'saves'),'original',*w.split()) for k,w in enumerate(('sword dual great','long hammer horn','lance gunlance lightbow','heavybow bow'))]
    ore=script('ore',MOD,STATES/'quest.ppst','uv','run','-q','mod/tests/goto_ore.py','PORT','100','',str(FILM/'ore.ppst'))
    return sum(await asyncio.gather(*old,ore))
async def film(name,new,state,log=None):
    folder=FILM/name/('new' if new else 'old'); folder.mkdir(parents=True,exist_ok=True); [p.unlink() for p in folder.glob('*.jpg')]
    scene=SCENES[name]; pid,port=emulator(name,MOD if new or 'saves' not in str(state) else ORIGINAL,state); await asyncio.sleep(2.5)
    async def go(g):
        if state.parent==STATES and name!='wind' or state==FILM/'ore.ppst': assert await patch(g,new); await asyncio.sleep(.3)
        await g.ask('game.speed.set',percent=1000); f=Film(g,new,folder); await f.start(); await scene[1](f); await f.tick(150 if name=='wind' else 6); f.filming=True # the messages of the emulator go away
        if new: await f.play(scene[2]); await f.rest()
        else: await f.again([[[OTHER.get(name,{}).get(k,k) for k in on],st] for on,st in log])
        await f.end(); return f.log
    try: return await run(go,port)
    finally: await close(pid)

FONT='/System/Library/Fonts/Supplemental/Arial Unicode.ttf'
def join(name,log):
    """both sides, their names and the buttons -> one moving picture, and a sheet to look at"""
    a=sorted((FILM/name/'new').glob('*.jpg')); b=sorted((FILM/name/'old').glob('*.jpg')) if SCENES[name][0][1] else []; w,h=(420,238) if b else (560,317); font=ImageFont.truetype(FONT,19)
    shown=[]; keep=[] # a tap is one or two pictures: show it a little longer
    for k in range(len(a)):
        on,st=log[min(2*k,len(log)-1)]; on={*on,*(log[2*k-1][0] if k else ())}; now=[SIGN[q] for q in SIGN if q in on]
        way={v:q for q,v in (('▲',(0,1)),('▼',(0,-1)),('◀',(-1,0)),('▶',(1,0)))}.get(tuple(st)); now=(['stick '+way] if way else [])+now
        if now: keep=[now,5]
        elif keep: keep[1]-=1
        shown.append(' + '.join(keep[0]) if keep and keep[1]>0 else '')
    frames=[]; gap=6 if b else 0; W_=w*2+gap if b else w
    for k,p in enumerate(a):
        c=Image.new('RGB',(W_,h+28),(24,24,28)); d=ImageDraw.Draw(c); sides=[(b[min(k,len(b)-1)],'Original'),(p,'Reunited')] if b else [(p,'')]
        for n,(q,text) in enumerate(sides):
            x=n*(w+gap); c.paste(Image.open(q).crop(CROP.get(name,(0,0,960,544))).resize((w,h),Image.LANCZOS),(x,28)); d.text((x+8,0),text,font=font,fill=(235,235,235) if n==0 else (255,200,90))
        if name!='wind': t=shown[k]; d.text((W_-10-d.textlength(t,font=font),0),t,font=font,fill=(255,255,255))
        for q,o in OTHER.get(name,{}).items(): t=shown[k].replace(SIGN[q],SIGN[o]); d.text((w-10-d.textlength(t,font=font),0),t,font=font,fill=(255,255,255))
        frames.append(c)
    OUT.mkdir(parents=True,exist_ok=True); to=OUT/f'{name}.webp'; frames[0].save(to,save_all=True,append_images=frames[1:],duration=67,loop=0,quality=48,method=4)
    n=12; pick=[frames[round(i*(len(frames)-1)/(n-1))] for i in range(n)]; cols=2 if b else 3; W2,H2=pick[0].size; s=Image.new('RGB',(cols*W2,(n+cols-1)//cols*H2))
    for i,c in enumerate(pick): s.paste(c,(i%cols*W2,i//cols*H2))
    s.save(FILM/f'{name}.png'); return len(frames),to.stat().st_size
async def scene(name,gate):
    async with gate:
        t=time.time()
        try:
            new,old=SCENES[name][0]; log=await film(name,True,new); (FILM/name/'log.json').write_text(json.dumps(log))
            if old: await film(name,False,old,log)
            n,size=await asyncio.to_thread(join,name,log); print('ok  ',name,f'{n/15:.1f} s, {size/1e6:.2f} MB ({time.time()-t:.0f} s to make)',flush=True); return 0
        except Exception as e: print('FAIL',name,type(e).__name__,e,flush=True); return 1
async def main():
    if sys.argv[1:]==['prepare']: return await prepare()
    gate=asyncio.Semaphore(6); return sum(await asyncio.gather(*(scene(n,gate) for n in sys.argv[1:] or SCENES)))
if __name__=='__main__': sys.exit(asyncio.run(main()))
