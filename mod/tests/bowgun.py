# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The bowguns with the moves of Portable 3rd (mod/src/bowgun.c): roll, steps, side rolls, the quick shot after the blow, the crouched fire of the heavy gun. Two to three minutes.
    uv run mod/tests/bowgun.py <port> light|heavy
Start from the save build/saves/lightbow.ppst or heavybow.ppst of this build (mod/play.sh saves lightbow heavybow). Ways and frames are those measured in P3 with the same presses."""
import sys,asyncio,time; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
SMALL,MIDDLE,LARGE,BLOW,RAISE,LEAN,ROLL,RIGHT,LEFT,BACK=1405,1401,1408,1413,1434,1435,1011,1012,1013,1014
CROUCH,RISE,WAIT,FIRE,BIG,CLICK=1436,1437,1438,1441,1444,1447
NAMES={ROLL:'roll',RIGHT:'side +',LEFT:'side -',BACK:'back',RAISE:'raise',LEAN:'lean',BLOW:'blow',SMALL:'shot',MIDDLE:'middle shot',LARGE:'large shot',CROUCH:'crouch',RISE:'rise',WAIT:'wait',FIRE:'fire',BIG:'big fire',CLICK:'click'}
async def load(g,x):
    """ammunition in the bag and in the gun"""
    bag=0x6AEA6+await g.u32(0x89CC438); await g.wr(bag,struct.pack('<HhHhHh',0x5F,90,0x61,60,0x64,60)); await g.wr(x+0x686,bytes(2)); b=lambda **k: g.ask('input.buttons.send',buttons=k)
    if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(2.5)
    await b(ltrigger=True); await asyncio.sleep(.4); await g.press('triangle'); await asyncio.sleep(.6); await b(ltrigger=False); await asyncio.sleep(.4); await g.press('triangle'); await asyncio.sleep(3)
async def f(g):
    bad=0; light=sys.argv[2]=='light'
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    await patch(g,True); x=await g.me(); check((await g.rd(x+0x1E8,1))[0]==(5 if light else 1),f'the hunter has a {sys.argv[2]} bowgun'); home=await g.pos(); await load(g,x)
    clip=(await g.rd(x+0x67C,1))[0]; check(clip>1,f'loaded: {clip}'); b=lambda *on,off=(): g.ask('input.buttons.send',buttons={**{k:True for k in on},**{k:False for k in off}})
    async def st():
        r=await g.rd(x+0x90,0x298); return struct.unpack_from('<H',r,0x294)[0],struct.unpack_from('<f',r)[0]
    async def until(want,frame,s=8):
        t=time.time()
        while time.time()-t<s:
            m,a=await st()
            if m==want and a>=frame: return a
        return None
    async def follow(s):
        t=time.time(); r=[]
        while time.time()-t<s:
            m,a=await st()
            if m in (1001,WAIT) and r and r[-1][0]==m: continue
            if not r or r[-1][0]!=m or a<r[-1][1]-1: r.append([m,round(a)])
            r[-1][1]=round(a)
        return r
    async def rest(stamina=600):
        await b(off=('circle','cross','select')); await g.stick(0,0); await asyncio.sleep(.8); await g.wr(x+0x200,struct.pack('<3f',*home)); await g.wr(x+0x55A,struct.pack('<h',stamina)); await g.wr(x+0x67C,bytes([clip]))
        await g.wr(x+0x1F4,struct.pack('<H',0xF1C7)); await g.wr(x+0x320,struct.pack('<H',0xF1C7)); await g.press('ltrigger'); await asyncio.sleep(1)
    async def way(d):
        if d is not None: t=math.radians(d); await g.stick(-math.sin(t),math.cos(t)); await asyncio.sleep(.05)
    async def tap(*k,s=.1): await b(*k); await asyncio.sleep(s); await b(off=k)
    async def gone(q):
        """how far ahead, how far to the side, turned"""
        p=await g.pos(); a=0xF1C7/65536*math.tau; dx,dz=p[0]-q[0],p[2]-q[2]; h=struct.unpack('<H',await g.rd(x+0x1F4,2))[0]; return round(dx*math.sin(a)+dz*math.cos(a)),round(dx*math.cos(a)-dz*math.sin(a)),(h-0xF1C7+0x8000)%65536-0x8000
    names=lambda r: [NAMES[m] for m,_ in r if m in NAMES]; near=lambda p,w: abs(p[0]-w[0])<=20 and abs(p[1]-w[1])<=20 and p[2]==0
    AHEAD={ROLL:(474,0),BACK:(-281,0),RIGHT:(0,236) if light else (0,377),LEFT:(0,-230) if light else (0,-383)}
    # standing; in the first ticks the stick alone would make a step, so both come together
    for d in (None,0,50,70,90,-90,180):
        await rest(); q=await g.pos(); await way(d) if d is None else None; t=math.radians(d or 0)
        if d is not None: await g.stick(-math.sin(t),math.cos(t))
        await b('cross'); await asyncio.sleep(.15); await b(off=('cross',)); await g.stick(0,0); s=(await g.rd(x+0x55A,2)); r=await follow(1.8); p=await gone(q)
        want=ROLL if not light or d in (0,50) else BACK; check(names(r)==[NAMES[want]] and near(p,AHEAD[want]),f'standing, cross, stick {d}: {names(r)} {p}, P3 {NAMES[want]} {AHEAD[want]}')
    await rest(); await g.wr(x+0x55A,struct.pack('<h',60)); await tap('cross'); r=await follow(.6); check(names(r)==[],f'without stamina: nothing {names(r)}')
    # out of a shot
    for d in (None,0,90,-90,180):
        await rest(); await tap('circle'); await until(SMALL,24); q=await g.pos(); await way(d); await b('cross'); await asyncio.sleep(.1); await b(off=('cross',)); await g.stick(0,0); r=await follow(1.9); p=await gone(q)
        want={None:BACK if light else ROLL,0:ROLL,90:RIGHT,-90:LEFT,180:BACK if light else LEFT}[d]; check(names(r)[-1:]==[NAMES[want]] and len(names(r))<3 and near(p,AHEAD[want]),f'after a shot, stick {d}: {names(r)} {p}, P3 {NAMES[want]} {AHEAD[want]}')
    await rest(); await tap('circle'); await until(SMALL,6); await tap('cross',s=.08); r=await follow(1); check(names(r)==['shot'],f'cross at frame 6 of a shot: too early {r}')
    rec,=struct.unpack('<H',await g.rd(x+0x4EA,2)); was=await g.rd(0x89786B4,128); own=await g.rd(0x8960BA7+rec*28,1); await g.wr(0x8960BA7+rec*28,b'\0')
    for motion,value,frame in ((MIDDLE,10,84),(LARGE,20,110)): # ammunition with more recoil: P3 lets go at these frames, plus 4 for where its motions start
        for i in range(64): await g.wr(0x89786B4+2*i,bytes([value]))
        await rest(); await g.ask('game.speed.set',percent=40); await tap('circle',s=.3); last=None; t=time.time(); k=0
        while time.time()-t<12:
            m,a=await st(); k+=1; await b('cross') if k%2 else await b(off=('cross',)); await asyncio.sleep(.08)
            if last and m!=motion: break
            if m==motion and a: last=a
        await b(off=('cross',)); await g.ask('game.speed.set',percent=100); check(last is not None and frame-6<=last<=frame+8,f'{NAMES[motion]}: cross takes at frame {last}, P3 {frame} + 4')
    await g.wr(0x89786B4,was); await g.wr(0x8960BA7+rec*28,own); await asyncio.sleep(1)
    # the blow, and what follows it
    await rest(); await tap('select'); r=await follow(2); check(names(r)==['blow'] and r[0][1]>=84,f'SELECT: the blow {r}')
    for frame,ok in ((30,0),(50,1)):
        await rest(); await tap('select'); await until(BLOW,frame); await tap('circle'); r=await follow(1.4); left=(await g.rd(x+0x67C,1))[0]; check(names(r)==(['blow','raise','shot'] if ok else ['blow']) and left==clip-ok,f'circle at frame {frame} of the blow: {names(r)}, {clip-left} shot')
    await rest(); await g.wr(x+0x67C,b'\0'); await tap('select'); await until(BLOW,50); await tap('circle'); r=await follow(1); check('raise' not in names(r),f'circle with an empty gun {names(r)}')
    for d in (None,0,90,-90):
        await rest(); await tap('select'); await until(BLOW,48); q=await g.pos(); await way(d); await tap('cross'); await g.stick(0,0); r=await follow(1.9); p=await gone(q)
        want={None:[LEAN,BACK] if light else [ROLL],0:[ROLL],90:[RIGHT],-90:[LEFT]}[d]; check([q for q in names(r) if q!='blow']==[NAMES[w] for w in want] and near(p,AHEAD[want[-1]]),f'after the blow, stick {d}: {names(r)} {p}')
    if light: # a second step, no third
        await rest(); q=await g.pos(); await tap('cross'); await until(BACK,30); await tap('cross'); r=await follow(.6); await until(BACK,32); await tap('cross'); r+=await follow(1.3); p=await gone(q); check(names(r).count('back') in (2,3) and -600<p[0]<-500,f'cross three times: two steps {r} {p}, P3 -562')
        await rest(); await tap('cross'); await until(BACK,30); await way(90); await tap('cross'); await g.stick(0,0); r=await follow(1.5); check(names(r)[-1]=='side +' and len(names(r))<3,f'back, then to the side {names(r)}')
        await rest(); await tap('cross'); await until(BACK,8); await tap('cross',s=.06); r=await follow(1.3); check(names(r)==['back'],f'cross too early: one step {r}')
    if light: await rest(); await tap('triangle','circle'); r=await follow(1.8); check('blow' in names(r),f'triangle and circle: the blow as before {names(r)}')
    else:
        bag=0x6AEA6+await g.u32(0x89CC438)
        async def left(): return struct.unpack('<h',await g.rd(bag+6,2))[0],struct.unpack('<h',await g.rd(x+0x7C6,2))[0],(await g.rd(x+0x67C,1))[0]
        async def full(): await g.wr(bag+6,struct.pack('<h',60)); await g.wr(x+0x646,b'\x3c')
        async def down(): await rest(); await full(); await tap('triangle','circle'); await until(WAIT,0); await tap('circle'); await asyncio.sleep(.6) # with a belt: before, cross does nothing, as in P3
        q=await g.pos(); await rest(); q=await g.pos(); await tap('triangle','circle'); r=await follow(2.9); p=await gone(q); check(names(r)==['crouch','wait'] and r[0][1]>=152 and near(p,(14,0)),f'triangle and circle: down {r} {p}, P3 156 frames, 14')
        await tap('cross'); await asyncio.sleep(.5); m,_=await st(); check(m==WAIT,'cross before the belt: nothing, as in P3'); await full()
        await tap('circle'); await asyncio.sleep(.6); v=await left(); check(v==(60,30,clip),f'circle puts the belt in: bag, belt, clip {v}')
        await g.ask('game.speed.set',percent=40); await b('circle'); at=[]; was=v[0]; t=time.time(); last=0 # the frame of the motion at each repeat
        while time.time()-t<6:
            m,a=await st()
            if m==FIRE and a<last-10: at.append(round(last))
            last=a if m==FIRE else 0
        await b(off=('circle',)); await g.ask('game.speed.set',percent=100); await asyncio.sleep(1.2); v=await left(); check(len(at)>=2 and all(40<=a<=46 for a in at) and v[0]-60==v[1]-30<-2,f'circle held: again at frames {at}, P3 42-44; {v}')
        await tap('cross'); await follow(1.6); await rest(); await full(); await tap('triangle','circle'); await until(CROUCH,70); await tap('circle'); await until(WAIT,0); await asyncio.sleep(.1); v=await left(); check(v[1]==30,f'circle at frame 70 of the crouching is kept: belt {v}'); await asyncio.sleep(.5); q=await g.pos()
        for name in ('select','triangle','square'): await tap(name); await asyncio.sleep(.4)
        await way(90); await asyncio.sleep(.4); await g.stick(0,0); m,_=await st(); check(m==WAIT and (await gone(q))[2]==0,'select, triangle, square, stick: nothing, as in P3')
        await b('rtrigger'); await asyncio.sleep(.3); await b('right'); await asyncio.sleep(.5); await b(off=('right','rtrigger')); t=(await gone(q))[2]; check(t<-3000,f'R and right: turned {t}')
        await g.wr(x+0x7C6,struct.pack('<h',2)); await b('circle'); r=await follow(4.5); v2=await left(); await b(off=('circle',)); check(v2[1]==0 and 'click' in names(r) and 60-v2[0]==2,f'two rounds left, then the click {names(r)} {v2}'); await asyncio.sleep(2)
        await tap('cross'); r=await follow(1.8); check('rise' in names(r) and max(a for m,a in r if m==RISE)>=80,f'cross: up {r}')
        for d,want in ((None,ROLL),(90,RIGHT),(-90,LEFT)):
            await down(); await tap('cross'); await until(RISE,34); q=await g.pos(); await way(d); await tap('cross'); await g.stick(0,0); r=await follow(1.8); p=await gone(q); check(names(r)[-1:]==[NAMES[want]] and near(p,AHEAD[want]),f'up, then cross, stick {d}: {names(r)} {p}')
        await down(); await tap('cross'); await until(RISE,8); await tap('cross',s=.06); r=await follow(1.6); check(names(r)==['rise'],f'cross too early: up only {names(r)}')
        rec,=struct.unpack('<H',await g.rd(x+0x4EA,2)); was=await g.rd(0x89786B4,128); own=await g.rd(0x8960BA7+rec*28,1); await g.wr(0x8960BA7+rec*28,b'\0') # large recoil
        for i in range(64): await g.wr(0x89786B4+2*i,bytes([20]))
        await down(); await b('circle'); r=await follow(3); await b(off=('circle',)); await asyncio.sleep(2); v=await left()
        big=[a for m,a in r if m==BIG]; check(len(big)>=2 and 90<=big[0]<=98,f'large recoil: {r}, P3 again at 94; {v}'); await tap('cross'); await follow(1.6)
        await g.wr(0x89786B4,was); await g.wr(0x8960BA7+rec*28,own)
        kind=await g.rd(x+0x55C,1); await rest(); await g.wr(x+0x55C,b'\0'); await tap('triangle','circle'); r=await follow(7.5); check(names(r)==['crouch','wait','click','rise'] or names(r)==['crouch','click','rise'],f'ammunition that does not suit: up again {names(r)}'); await g.wr(x+0x55C,kind)
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
