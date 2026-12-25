# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe against a Popo that is held in its place: damage of every kind of move; then run, roll and sheathe in sword mode.
    uv run mod/tests/switch_axe_hits.py <port> [folder for pictures]
Start from the save state `popo`: a quest of the village chief, area 99, the axe of the save game on the back."""
import sys,asyncio; from drive import *
async def monsters(g,m):
    """objects like the hunter that have some health: position at 0x200 and again at 0x210, health at 0x2E4"""
    import numpy as np; r=b''.join([await g.rd(0x9000000+i,0x100000) for i in range(0,0x1000000,0x100000)]); w=np.frombuffer(r,'<f4'); u=np.frombuffer(r,'<u4')
    o=np.arange(0,len(w)-0x100,4); i=o+0x80; h=np.frombuffer(r,'<i2')[(o+0xB9)*2]
    with np.errstate(all='ignore'):
        P=np.stack([w[i],w[i+1],w[i+2]]); Q=np.stack([w[i+4],w[i+5],w[i+6]])
        ok=(abs(P-Q)<60).all(0)&(abs(P)<40000).all(0)&((abs(P)>50).sum(0)>=2)&(u[o]>0x8800000)&(u[o]<0xA000000)&(h>0)&(h<=102)
    return [a for a in (0x9000000+4*int(k) for k in o[ok]) if a!=m]
async def f(g):
    bad=0; now=asyncio.get_running_loop().time
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await patch(g,True); m=await g.me(); O=await monsters(g,m); print('monsters',len(O)); here=await g.pos()
    o=min([(math.dist(struct.unpack('<3f',await g.rd(k+0x200,12)),here),k) for k in O])[1]; p=struct.unpack('<3f',await g.rd(o+0x200,12))
    far=[(p[0]+2500+400*j,p[1],p[2]) for j in range(len(O))]
    async def place(e,q): await g.wr(e+0x200,struct.pack('<3ff3f',*q,1,*q))
    async def send(*b,on=True): await g.ask('input.buttons.send',buttons={k:on for k in b})
    async def tap(b): await send(*b.split('+')); await asyncio.sleep(.1); await send(*b.split('+'),on=False)
    async def byte(a): return (await g.rd(m+a,1))[0]
    async def motion(): return struct.unpack('<H',await g.rd(m+0x324,2))[0]
    await tap('circle'); await asyncio.sleep(1); await tap('triangle'); await asyncio.sleep(3) # the state has the menu open
    seen=[]
    async def attack(buttons,sword,pause=.6):
        if await byte(0x7C5)!=sword: await g.wr(m+0x1140,struct.pack('<h',100)); await tap('rtrigger'); await asyncio.sleep(2)
        await g.wr(m+0x1140,struct.pack('<h',100)); await g.wr(m+0x2E4,struct.pack('<h',100)); a=struct.unpack('<H',await g.rd(o+0x1F4,2))[0]/65536*math.tau+math.pi/2
        q=(p[0]+math.sin(a)*170,p[1]+20,p[2]+math.cos(a)*170); h=int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF
        await place(m,q)
        await g.wr(m+0x1F4,struct.pack('<I',h)); await g.wr(m+0x320,struct.pack('<H',h)); await g.wr(o+0x2E4,struct.pack('<h',101)); await asyncio.sleep(.7); # the hunter lands
        lost=[]; seen.clear()
        async def keys():
            for b in buttons.split(','): # a@60: at frame 60 of the motion
                b,_,at=b.partition('@'); end=now()+3
                while at and now()<end and not (await motion()>1400 and int(at)<=struct.unpack('<f',await g.rd(m+0x90,4))[0]<int(at)+14): await asyncio.sleep(.01)
                await tap(b); await asyncio.sleep(pause)
        for j,e in enumerate(O): await place(e,p if e==o else far[j]) # the others stay away, or they knock the hunter down
        t=asyncio.create_task(keys()); last=101; quiet=now()
        while not t.done() or now()-quiet<.35:
            await place(o,p)
            v=struct.unpack('<h',await g.rd(o+0x2E4,2))[0]; n=await motion()
            if n>1400: quiet=now()
            if n>1400 and n-1400 not in seen: seen.append(n-1400)
            if v<last: lost.append((n-1400,last-v)); last=101; await g.wr(o+0x2E4,struct.pack('<h',101))
            await asyncio.sleep(.005)
        return lost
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
    for _ in range(3):
        d=await attack('triangle+circle,triangle@84'+',triangle'*14,1,.06); print('    ',d,seen)
        if d and d[-1][0]==0x19: break
    check(len(d)>=6 and d[-1][0]==0x19 and d[-1][1]>40,f'discharge: {d}'); check(await byte(0x7C5)==0,'axe mode afterwards'); await asyncio.sleep(1.5)
    await g.wr(m+0x1140,struct.pack('<h',100)); await tap('rtrigger'); await asyncio.sleep(2); await place(o,(p[0]+2500,p[1],p[2])); a=await g.pos(); await g.stick(0,-1); await asyncio.sleep(.8); n=await motion(); b=await g.pos()
    check(await byte(0x7C5)==1 and n==1004 and math.dist(a,b)>60,f'runs in sword mode: motion {n}, {math.dist(a,b):.0f} away'); await tap('cross'); await asyncio.sleep(.3); n=await motion(); await g.stick(0,0); await asyncio.sleep(1.5)
    check(n not in (1001,1004),f'rolls: motion {n}'); check(await byte(0x7C5)==1,'still in sword mode'); await tap('square'); await asyncio.sleep(2.2); check(await byte(0x410)&8==0 and await byte(0x7C5)==0,'sheathed, axe mode')
    if len(sys.argv)>2: await g.shot(f'{sys.argv[2]}/hits.png')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
