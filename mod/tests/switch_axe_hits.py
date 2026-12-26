# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe against a Popo that is held in its place: damage of every kind of move; then run, roll and sheathe in sword mode.
    uv run mod/tests/switch_axe_hits.py <port> [folder for pictures]
Start from the save state `popo` of this build (mod/play.sh states; mod/tests/hits.sh does all): a quest of the village chief, area 99, the axe of the save game on the back."""
import sys,asyncio; from drive import *
async def f(g):
    bad=0; now=asyncio.get_running_loop().time
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await current(g); m=await g.me(); O=await monsters(g,m); print('monsters',len(O)); here=await g.pos()
    o=min([(math.dist(struct.unpack('<3f',await g.rd(k+0x200,12)),here),k) for k in O])[1]; p=struct.unpack('<3f',await g.rd(o+0x200,12))
    far=[(p[0]+2500+400*j,p[1],p[2]) for j in range(len(O))]
    async def place(e,q): await g.wr(e+0x200,struct.pack('<3ff3f',*q,1,*q))
    async def send(*b,on=True): await g.ask('input.buttons.send',buttons={k:on for k in b})
    async def tap(b): await send(*b.split('+')); await asyncio.sleep(.1); await send(*b.split('+'),on=False)
    async def byte(a): return (await g.rd(m+a,1))[0]
    async def motion(): return struct.unpack('<H',await g.rd(m+0x324,2))[0]
    await tap('circle'); await asyncio.sleep(1); await tap('triangle'); await asyncio.sleep(3) # the state has the menu open
    seen=[]
    async def attack(buttons,sword,pause=.6,speed=100): # half speed: many quick presses are not lost, also on a busy computer
        if await byte(0x7C5)!=sword: await g.wr(m+0x1140,struct.pack('<h',100)); await tap('rtrigger'); await asyncio.sleep(2)
        await g.wr(m+0x1140,struct.pack('<h',100)); await g.wr(m+0x2E4,struct.pack('<h',100)); a=struct.unpack('<H',await g.rd(o+0x1F4,2))[0]/65536*math.tau+math.pi/2
        q=(p[0]+math.sin(a)*170,p[1]+20,p[2]+math.cos(a)*170); h=int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF
        await place(m,q)
        await g.wr(m+0x1F4,struct.pack('<I',h)); await g.wr(m+0x320,struct.pack('<H',h)); await g.wr(o+0x2E4,struct.pack('<h',101)); await asyncio.sleep(.7); # the hunter lands
        lost=[]; seen.clear()
        async def keys():
            for b in buttons.split(','): # a@60: at frame 60 of the motion
                b,_,at=b.partition('@'); end=now()+300/speed
                while at and now()<end and not (await motion()>1400 and int(at)<=struct.unpack('<f',await g.rd(m+0x90,4))[0]<int(at)+14): await asyncio.sleep(.01)
                await tap(b); await asyncio.sleep(pause)
        for j,e in enumerate(O): await place(e,p if e==o else far[j]) # the others stay away, or they knock the hunter down
        await g.ask('game.speed.set',percent=speed); t=asyncio.create_task(keys()); last=101; quiet=now()
        while not t.done() or now()-quiet<35/speed:
            await place(o,p)
            v=struct.unpack('<h',await g.rd(o+0x2E4,2))[0]; n=await motion()
            if n>1400: quiet=now()
            if n>1400 and n-1400 not in seen: seen.append(n-1400)
            if v<last: lost.append((n-1400,last-v)); last=101; await g.wr(o+0x2E4,struct.pack('<h',101))
            await asyncio.sleep(.005)
        await g.ask('game.speed.set',percent=100); return lost
    G.lock=asyncio.Lock(); ask=G.ask
    async def one(s,e,**k):
        async with G.lock: return await ask(s,e,**k)
    G.ask=one # two tasks share the connection
    for name,b,sword,least in (('chop','triangle',0,1),('slash, rising slash','circle,triangle@62',0,2),('rising slash, wild swings','triangle+circle,circle@58',0,2),
                               ('cut, double cut','triangle,triangle@60',1,2),('rising cut, cut','circle,circle@44',1,2)):
        for _ in range(3): # a hit of the monster can stop the hunter
            d=await attack(b,sword,.3)
            if len(d)>=least: break
        check(len(d)>=least,f'{name}: {d}, motions {seen}')
    for _ in range(3): # each round of the wild swings has two blows
        d=await attack('triangle+circle,circle@58'+',circle'*40,0,.06,50); k=[v for n,v in d if n==5]
        if len(k)>=6: break
    check(len(k)>=6,f'wild swings again and again: {k}')
    for _ in range(6): # the Popo flinches, and some of the short blows miss it
        d=await attack('triangle+circle,triangle@84'+',triangle'*28,1,.06,50); print('    ',d,seen)
        if len(d)>=6 and d[-1][0]==0x19: break
    check(len(d)>=6 and d[-1][0]==0x19 and d[-1][1]>40,f'discharge: {d}'); check(await byte(0x7C5)==0,'axe mode afterwards'); await place(o,(p[0]+2500,p[1],p[2])); await asyncio.sleep(1.5) # nobody holds the Popo now, and its push would take the next button
    await g.wr(m+0x1140,struct.pack('<h',100)); await tap('rtrigger'); await asyncio.sleep(2); a=await g.pos(); await g.stick(0,-1); await asyncio.sleep(.8); n=await motion(); b=await g.pos()
    check(await byte(0x7C5)==1 and n==1004 and math.dist(a,b)>60,f'runs in sword mode: motion {n}, {math.dist(a,b):.0f} away'); await tap('cross'); await asyncio.sleep(.3); n=await motion(); await g.stick(0,0); await asyncio.sleep(1.5)
    check(n not in (1001,1004),f'rolls: motion {n}'); check(await byte(0x7C5)==1,'still in sword mode'); await tap('square'); await asyncio.sleep(2.2); check(await byte(0x410)&8==0 and await byte(0x7C5)==0,'sheathed, axe mode')
    if len(sys.argv)>2: await g.shot(f'{sys.argv[2]}/hits.png')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
