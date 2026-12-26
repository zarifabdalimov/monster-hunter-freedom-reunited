# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe against large monsters, in real quests of the village chief.
    uv run mod/tests/axe_hunt.py <port> bounce [picture prefix]      state hunt_10312, Basarios: blades that bounce off, in both modes
    uv run mod/tests/axe_hunt.py <port> discharge [picture prefix]   state hunt_10110, Yian Kut-Ku: stab, shaking, blast
    uv run mod/tests/axe_hunt.py <port> hurt [picture prefix [modes|morph|discharge]] hunt_10110: hit in every mode, and in each part of the discharge
    uv run mod/tests/axe_hunt.py <port> end [picture prefix]         hunt_10110: the last blow, the reward, back in the village
    uv run mod/tests/axe_hunt.py <port> whole                        hunt_10110: all of its health, ten to twenty minutes
The states come from mod/tests/hunt.py (`build/ppsspp-test/states/hunt_<quest>.ppst`)."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from hunt import *
class Fight:
    async def start(s,g,kind):
        s.g=g; s.m=await g.me(); s.k=await large(g,kind); assert s.k,'no monster'; s.log=[]; s.held=None; s.keep=True; s.chase=False; s.shown=ours('shown'); s.rounds={}; s.state=ours('state')+12*((await g.rd(s.m+0x1E6,1))[0]&3) # State of axe.c
        s.home=(await s.look())['mpos']; return s
    async def look(s):
        t=now(); a=await s.g.rd(s.m+0x90,0x764); b=await s.g.rd(s.k+0x90,0x2A0); f=lambda b,o,t: struct.unpack_from(t,b,o-0x90)[0]
        if now()-t>3: print(f'      no answer for {now()-t:.0f} seconds')
        return dict(motion=f(a,0x324,'<H'),frame=f(a,0x90,'<f'),health=f(a,0x2E4,'<h'),group=a[0x208],pos=struct.unpack_from('<3f',a,0x170),sword=a[0x735],drawn=a[0x380]>>3&1,hand=a[0x762],
                    mhealth=f(b,0x2E4,'<h'),mpos=struct.unpack_from('<3f',b,0x170),mangle=f(b,0x1F4,'<H'),mmotion=f(b,0x324,'<H'))
    async def hold(s,on=True):
        """the monster stands still, from a moment on when it does nothing"""
        if on and not s.held: await s.watch(8,lambda r: r['mmotion'] in (1001,1029,1051,1080) and r['mpos'][1]<300)
        if on and not s.held: s.speed=[await s.g.rd(s.k+a,4) for a in (0x94,0xD4)]
        if not on and s.held:
            for a,v in zip((0x94,0xD4),s.speed): await s.g.wr(s.k+a,v)
        s.held=(await s.look())['mpos'] if on else None
    async def watch(s,t,until=None):
        """looks all the time; what changed goes into s.log"""
        end=now()+t
        while now()<end:
            r=await s.look(); L=s.log
            if r['motion']==SHAKE and r['group']==1: b=await s.g.rd(s.state,8); s.rounds.update({b[6]:max(s.rounds.get(b[6],0),b[4])} if b[6] else {}) # 0: the first round has not begun
            if not L or any(r[k]!=L[-1][k] for k in ('motion','health','mhealth','group')): L.append(r)
            if s.keep and r['health']<70: await s.g.wr(s.m+0x2E4,struct.pack('<h',100))
            if s.held:
                await s.g.wr(s.k+0x94,bytes(4)); await s.g.wr(s.k+0xD4,bytes(4))
                if math.dist(r['mpos'],s.held)>5: await to(s.g,s.k,s.held)
            if until and until(r): return r
            if s.chase and r['group']!=2 and math.dist(r['pos'],r['mpos'])>330: await s.near(230,0) # always before its beak
            await S(.01)
    async def press(s,b,t=.07):
        k=b.split('+')
        for on in (True,False): await s.g.ask('input.buttons.send',buttons={x:on for x in k}); await s.watch(t if on else .03)
    async def near(s,way,side):
        """the hunter to a place around the monster (side: angle from its head, 65536 for a turn), looking at it"""
        r=await s.look(); a=(r['mangle']+side)/65536*math.tau; p=r['mpos']; q=(p[0]+math.sin(a)*way,p[1]+20,p[2]+math.cos(a)*way)
        await to(s.g,s.m,q); await turn(s.g,s.m,int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536))
    async def away(s):
        """out of its way, on the side of the middle of the area: the edge has exits"""
        r=await s.look(); a=math.atan2(s.home[0]-r['mpos'][0],s.home[2]-r['mpos'][2])/math.tau*65536-r['mangle']; await s.near(900,int(a) if math.dist(s.home,r['mpos'])>200 else 32768)
    async def gauge(s,v=100): await s.g.wr(s.m+0x1140,struct.pack('<h',v))
    async def stands(s,sword,t=12):
        """on its feet with the drawn weapon, in this mode"""
        end=now()+t
        while now()<end:
            r=await s.look()
            if math.dist(r['pos'],r['mpos'])<700 and r['group']==0: await s.away(); await s.watch(.3); continue # out of its way
            if r['group']==0 and r['drawn'] and r['motion'] in (1001,1004,1):
                if r['sword']==sword: return True
                await s.gauge(); await s.press('rtrigger'); await s.watch(1.6)
            elif r['group']==0 and not r['drawn']: await s.press('triangle'); await s.watch(1.5)
            else: await s.watch(.15)
        return False
    def blows(s):
        """(attack motion, damage) of the log"""
        return [(b['motion']-1400,a['mhealth']-b['mhealth']) for a,b in zip(s.log,s.log[1:]) if a['mhealth']>b['mhealth'] and b['motion']>1400]
    def motions(s): return [k for k,_ in __import__('itertools').groupby(r['motion'] for r in s.log)]
bad=0
def check(ok,text):
    global bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
async def bounce(g,shot):
    F=await Fight().start(g,0x16)
    async def sharp(units,level): await g.wr(F.m+0x10F2,struct.pack('<h',units)); await g.wr(F.m+0x5F2,bytes([level]))
    async def one(sword,b,level):
        """from each side, until a blow lands; the motions behind it"""
        for side in (16384,32768,49152,24576,8192,40960):
            await F.hold(False); await F.stands(sword); await F.hold(); await sharp((30,0,150)[level],level); await F.gauge(); await F.near(240,side); await F.watch(.3); F.log=[]; await F.press(b)
            r=await F.watch(1.7,(lambda r:r['motion'] in (1444,1445) and r['frame']>=12) if shot else None)
            if r: await shot(f'{sword}{b[0]}{level}'); await F.watch(1)
            d=F.blows()
            if d: return d,[n-1400 for n in F.motions() if n>1400]
        return [],[]
    for sword,want in ((0,0x2C),(1,0x2D)):
        for b in ('triangle','circle'):
            for level in (0,2):
                d,n=await one(sword,b,level); back=want in n; name=f"{'sword' if sword else 'axe'}, {b}, {'red' if level==0 else 'yellow'}: damage {d}, motions {[hex(k) for k in n]}"
                if sword and level==2: check(d and not back and not {0x2C,0x2D}&set(n),name+' goes through, as in Portable 3rd')
                elif level==0: check(back and not ({0x2C,0x2D}-{want})&set(n),name+' bounces off')
                else: print('     ',name)
STAB,SHAKE,BLAST=1422,1423,1425
async def tapping(F,seconds,until=lambda r: False):
    """triangle again and again, as a hand does it"""
    end=now()+seconds
    while now()<end:
        for on in (True,False):
            await F.g.ask('input.buttons.send',buttons={'triangle':on})
            if r:=await F.watch(.05,until): await F.g.ask('input.buttons.send',buttons={'triangle':False}); return r
async def discharge(g,shot):
    F=await Fight().start(g,6); await F.hold()
    async def one(held,stop=False,name=None):
        """the motions, the damage of each blow, the presses that the game counted in each round of shaking. Again until nothing came between: the monster
        jumps away or hits the hunter. It is slow, or the pictures and buttons of a busy machine come too late for the frames 82-102."""
        for side in (16384,49152,8192,57344,32768)*4:
            await g.ask('game.speed.set',percent=100); await F.hold(held); await F.stands(1); await F.gauge(); await F.near(230,side)
            await F.watch(.25); F.log=[]; F.rounds={}; await g.ask('game.speed.set',percent=50); await F.press('triangle+circle')
            r=await F.watch(8,lambda r: r['motion']==STAB and r['frame']>=(62 if stop else 70) or r['group']==2)
            if not r or r['group']==2: continue
            if stop:
                await g.ask('game.speed.set',percent=15); r=await F.watch(8,lambda r: r['motion']!=STAB or r['frame']>=84)
                await F.press('triangle',.2); await g.ask('game.speed.set',percent=50); await F.watch(7)
                if any(n==0x16 for n,_ in F.blows()) and 2 not in [r['group'] for r in F.log]: break
                continue
            r=await tapping(F,3,lambda r: r['motion'] not in (STAB,SHAKE) or r['motion']==SHAKE and r['frame']>=20)
            if name: await shot(name+'shake')
            await tapping(F,9,lambda r: r['motion'] not in (STAB,SHAKE)); r=await F.look()
            if r['motion']==BLAST: await F.watch(2,lambda r: r['frame']>=22 or r['motion']!=BLAST)
            if name: await shot(name+'blast')
            await F.watch(5)
            if 2 in [r['group'] for r in F.log]: continue
            if any(n==0x16 for n,_ in F.blows()) and (BLAST in F.motions() or not held): break
        await g.ask('game.speed.set',percent=100); return [n-1400 for n in F.motions() if n>1400],F.blows(),[F.rounds[k] for k in sorted(F.rounds)]
    n,d,p=await one(True,name='held_' if shot else None); hits=lambda k: [v for m,v in d if m==k]
    check(n==[0x16,0x17,0x19] and hits(0x17) and d[-1][0]==0x19 and d[-1][1]>max(v for k,v in d if k!=0x19),f'it stands: motions {[hex(k) for k in n]}, stab {hits(0x16)}, shaking {hits(0x17)}, blast {hits(0x19)}, together {sum(v for _,v in d)}')
    check(len(p)==2 and min(p)>=4,f'the blast came after two rounds with at least 4 presses each: {p}')
    n,d,p=await one(False,name='free_' if shot else None); check(n==[0x16,0x17,0x19] and any(k in (0x16,0x17) for k,_ in d),f'it fights: motions {[hex(k) for k in n]}, damage {d}'); check(len(p)==2 and min(p)>=4,f'two rounds, too: {p}')
    check((await F.look())['sword']==0,'the axe afterwards')
    n,d,p=await one(True,stop=True); check(n==[0x16,0x17,0x16] and not hits(0x19),f'one press only: the blade is pulled out, no blast: {[hex(k) for k in n]}'); check(len(p)==1 and p[0]<4,f'after one round: {p}'); check((await F.look())['sword']==1,'the sword afterwards')
POSE=((0,0,133,1,0,0,133,0,1,0),(-180,0,113,.9,0,8,0,0,3,0),(-10,5,80,.9,0,8,0,1,1,0)) # poses[0] of axe.c: as an axe, as a sword, on the back
async def hurt(g,shot):
    F=await Fight().start(g,6)
    async def whole(name):
        """up again: stands, holds the axe in the right hand, its parts are those of the mode, and it can attack"""
        r=await F.watch(25,lambda r: r['group']==0 and r['motion'] in (1,1001)); 
        for _ in range(6): # hit again, or stunned, before it was out of the way
            await F.watch(12,lambda r: r['group']==0); await F.away(); await F.watch(.6); r=await F.look()
            if r['group']==0: break
        v=struct.unpack('<10f',await g.rd(F.shown,40))
        n=r['sword'] if r['drawn'] else 2; far=max(abs(a-b) for a,b in zip(v,POSE[n]))
        check(r['group']==0 and far<1 and r['hand']==(1 if r['drawn'] else 2),f"{name}: then {('axe','sword','stunned, on the back')[n]}, the parts are {far:.2f} from their places, hand {r['hand']}"); return r
    async def one(name,sword,buttons,when,taps=False,after=None):
        """until the monster hits the hunter while `when` holds"""
        for t in range(14):
            await F.stands(sword); await F.gauge(); await F.near(260,(0,4096,61440)[t%3]); await F.watch(.1); F.log=[]; F.chase=True
            if buttons: await F.press(buttons)
            hit=lambda r: r['group']==2
            r=await F.watch(3.2,lambda r: hit(r) or taps and r['motion']==STAB and r['frame']>=84)
            if r and not hit(r) and taps: r=await tapping(F,4,hit)
            F.chase=False; k=next((i for i,r in enumerate(F.log) if hit(r)),0)
            if k and when(F.log[k-1]):
                a=F.log[k-1]
                if shot: await F.watch(.25); await shot(name.replace(' ','_'))
                r=await whole(f"{name}: hit in motion {a['motion']}, reaction {F.log[k]['motion']}")
                check(r['sword']==(after if r['drawn'] else 0),f'{name}: the mode is {r["sword"]}') # many hits in a row stun, and the game puts the weapon away
                return
            await F.watch(.5)
        check(False,name+': the monster never hit the hunter then')
    part=sys.argv[4] if len(sys.argv)>4 else ''
    A=(('axe standing',0,None,lambda r: r['motion']<1100,False,0),('sword standing',1,None,lambda r: r['motion']<1100,False,1),('chop',0,'triangle',lambda r: r['motion']==1401,False,0),
       ('cut',1,'triangle',lambda r: r['motion']==1420,False,1))
    C=(('to the sword',0,'rtrigger',lambda r: r['motion']==1440,False,1),('to the axe',1,'rtrigger',lambda r: r['motion']==1441,False,0))
    B=(('stab',1,'triangle+circle',lambda r: r['motion']==STAB,False,1),('shaking',1,'triangle+circle',lambda r: r['motion']==SHAKE,True,1),('blast',1,'triangle+circle',lambda r: r['motion']==BLAST,True,0))
    for c in B if part=='discharge' else A if part=='modes' else C if part=='morph' else A+C+B: await one(*c)
    r=await F.look(); await F.stands(r['sword']); F.log=[]; await F.press('triangle'); await F.watch(1.5); check(any(n>1400 for n in F.motions()),'and attacks again')
async def end(g,shot):
    F=await Fight().start(g,6); await F.hold(); gs=await g.u32(0x89CC438); money=await g.u32(gs+0x696F0)
    for side in (16384,49152,8192,57344,0):
        await F.stands(0); await F.near(230,side); await F.watch(.3); await g.wr(F.k+0x2E4,struct.pack('<h',5)); F.log=[]; await F.press('triangle'); await F.watch(1.6)
        if (await F.look())['mhealth']<=0: break
    r=await F.look(); check(r['mhealth']<=0 and F.blows(),f'the last blow is ours: {F.blows()}'); F.held=None; await S(4)
    if shot: await shot('killed')
    await g.ask('game.speed.set',percent=600); t=now()
    while now()-t<30: # a minute of the game, then the reward
        await S(1); a=await g.rd(gs+0x1C,4); await S(.3)
        if a==await g.rd(gs+0x1C,4): break
    await S(1.5); await g.ask('game.speed.set',percent=300)
    if shot: await shot('reward')
    for b in ('down','down','cross','left','cross'): await g.press(b); await S(.6)
    for k in range(60):
        if await module(g)=='lobby_task.ovl': break
        await g.press('cross'); await S(.7)
        if shot and k==3: await shot('cleared')
    await g.ask('game.speed.set',percent=100); await S(6); x=await hunter(g); new=await g.u32(await g.u32(0x89CC438)+0x696F0)
    if shot: await shot('village')
    check(await module(g)=='lobby_task.ovl' and x and (await g.rd(x+0x1E8,1))[0]==11,f'back in the village with the axe, {new-money}z more, at {[round(v) for v in await g.pos()]}'); check(new-money>=1500,'the reward was paid')
async def whole(g,shot):
    """nothing is lowered: every point of its health goes by a blow of the axe; only the hunter is healed, and set down beside it"""
    F=await Fight().start(g,6); t=now(); total=[]; k=0; first=(await F.look())['mhealth']; hurt=0; part=await u16(g,F.k+0x29A)
    plan=((0,('triangle','circle@82'),1.6),(0,('triangle+circle',*['circle@58']*1,*['circle']*12),3),(1,('triangle','triangle@60','circle@86'),2),(1,('triangle+circle','triangle@84',*['triangle']*14),4),(0,('circle','triangle@62','triangle@76'),2.4))
    while now()-t<1500:
        r=await F.look()
        if r['mhealth']<=0: break
        area=await u16(g,F.k+0x29A)
        if area!=await u16(g,F.m+0x29A) and r['mpos'][1]<600:
            print('      it went to area',area); p=r['mpos']; await travel(g,F.m,area,(p[0]+500,p[1]+20,p[2])); await F.watch(3); F.home=p; continue
        if r['mpos'][1]>600: await F.watch(1); continue
        sword,keys,rest=plan[k%len(plan)]; k+=1; await F.stands(sword,5); await F.gauge(); await F.near(230,(16384,49152,8192,57344)[k%4]); F.log=[]
        for b in keys:
            b,_,at=b.partition('@')
            if at and not await F.watch(2,lambda r: r['group']!=0 and r['motion']>1400 and int(at)<=r['frame']<int(at)+16 or r['group']==2): break
            await F.press(b)
        await F.watch(rest,lambda r: r['motion']<1100); total+=F.blows(); hurt+=sum(b['group']==2 and a['group']!=2 for a,b in zip(F.log,F.log[1:]))
        if k%10==0: print(f"      {now()-t:.0f} s: health {(await F.look())['mhealth']}, {len(total)} blows, hit {hurt} times",flush=True)
    await F.watch(.5); r=await F.look(); check(r['mhealth']<=0,f"killed in {now()-t:.0f} s with {len(total)} blows, {sum(v for _,v in total)} of {first}; the hunter was hit {hurt} times")
    if shot: await shot('whole')
async def f(g):
    pre=sys.argv[3] if len(sys.argv)>3 and sys.argv[3]!='-' else None; assert await patch(g,True)
    async def shot(n): await g.shot(f'{pre}{n}.png')
    await {'bounce':bounce,'discharge':discharge,'hurt':hurt,'end':end,'whole':whole}[sys.argv[2]](g,shot if pre else None); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
