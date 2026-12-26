# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The bow of Portable 3rd (mod/src/bow.c): when the arc shot starts, what it costs, what may follow a shot or a blow, and the old moves. A minute and a half.
    uv run mod/tests/bow.py <port>
Start from the save build/saves/bow.ppst of this build (mod/play.sh saves bow). The frames are those measured in P3 with the same presses."""
import sys,asyncio,time; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
ARC,CHARGE,WALK=1521,1505,1504
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    await patch(g,True); x=await g.me(); check((await g.rd(x+0x1E8,1))[0]==10,'the hunter has a bow'); home=await g.pos()
    b=lambda *on,off=(): g.ask('input.buttons.send',buttons={**{k:True for k in on},**{k:False for k in off}}); u8=lambda at: g.rd(x+at,1)
    async def st():
        r=await g.rd(x+0x90,0x298); return struct.unpack_from('<H',r,0x296)[0],struct.unpack_from('<f',r)[0]
    async def until(want,frame,s=6):
        t=time.time()
        while time.time()-t<s:
            m,a=await st()
            if m in want and a>=frame: return a
        return None
    async def follow(s):
        """the motions of the next s seconds, with the last frame seen of each"""
        t=time.time(); r=[]
        while time.time()-t<s:
            m,a=await st()
            if not r or r[-1][0]!=m or a<r[-1][1]-1: r.append([m,a])
            r[-1][1]=a
        return r
    async def rest():
        await b(off=('triangle','circle','cross')); await g.stick(0,0); await asyncio.sleep(2.5); await g.wr(x+0x200,struct.pack('<3f',*home)); await g.wr(x+0x55A,struct.pack('<h',600)); await asyncio.sleep(.6)
    async def charge(frame,*more): await rest(); await b('triangle'); assert await until((CHARGE,),frame),'no charge'
    names=lambda r: [m for m,_ in r]
    await b('triangle'); await asyncio.sleep(1.5) # draws it
    await charge(122); await b('circle'); r=await follow(.35); await b(off=('circle',)); r+=await follow(2.2); check(ARC in names(r) and 1508 not in names(r),f'triangle held, circle at the third level: the arc {r}')
    i=max(k for k,(m,_) in enumerate(r) if m==ARC); check(88<=r[i][1]<=92,f'it runs to its end, frame {r[i][1]:.0f} of 92'); check(CHARGE in names(r[i:]),'triangle still held: the next charge')
    await charge(60); await b('circle'); await asyncio.sleep(.1); await b(off=('circle',)); r=await follow(.8); check(names(r)==[CHARGE],f'circle at the second level does nothing, the charge goes on {r}')
    await charge(122)
    for _ in range(12): await b('circle'); await asyncio.sleep(.05); await b(off=('circle',)); await asyncio.sleep(.05)
    r=await follow(.5); check(names(r)[0]==ARC and 1513 not in names(r),f'circle again and again: one arc {r}')
    await rest(); await b('triangle'); await until((CHARGE,),50); await g.stick(0,1); await until((WALK,1405,1505),0); await asyncio.sleep(1.4); w=await st(); a=(await g.rd(x+0x299,1))[0]; await b('circle'); r=await follow(.5); await g.stick(0,0)
    check(ARC in names(r),f'out of the walking charge, too: action {a:x}, {w} -> {r}')
    # a coating is used as by every shot
    items=0x6AEA6+await g.u32(0x89CC438); await g.wr(items+4,struct.pack('<Hh',COATING,5)); await g.wr(x+0x686,struct.pack('<H',1)); await g.wr(x+0x646,struct.pack('<H',5)); await asyncio.sleep(.5)
    left=lambda b: struct.unpack('<h',b)[0]
    await rest(); await b('triangle','circle'); await asyncio.sleep(.1); await b(off=('triangle','circle')); r=await follow(1.5); check(1404 in names(r) or 1504 in names(r),f'triangle and circle put a coating on {r}, slot {(await u8(0x5F6))[0]}')
    n=left(await g.rd(items+6,2)); await charge(122); await b('circle'); await asyncio.sleep(1.2); m=left(await g.rd(items+6,2)); check(n-m==1,f'the arc uses one coating: {n} -> {m}')
    await rest(); await g.wr(x+0x5F6,b'\xff')
    await charge(80); await b(off=('triangle',)); await until((1508,),12); await b('triangle','circle'); await asyncio.sleep(.1); await b(off=('triangle','circle')); r=await follow(1); check(1504 in names(r) and r[0][0]==1508 and r[0][1]<=44,f'after a shot a coating at frame 40 {r}, slot {(await u8(0x5F6))[0]}')
    for second,name,frame in ((0,'a blow',106),(1,'the second blow',110)):
        await rest(); await g.wr(x+0x5F6,b'\xff'); await b('circle'); await asyncio.sleep(.07); await b(off=('circle',))
        if second: await until((1513,),38); await b('circle'); await asyncio.sleep(.07); await b(off=('circle',))
        await until((1513+second,),frame-14); await b('triangle','circle'); await asyncio.sleep(.1); await b(off=('triangle','circle')); r=await follow(1); check(1504 in names(r) and frame-4<=r[0][1]<=frame+4,f'after {name} a coating at frame {frame} {r}')
    # what follows
    await charge(80); await b(off=('triangle',)); await until((1508,),10); await g.stick(0,1); r=await follow(1); await g.stick(0,0); check(names(r)[:2]==[1508,1104] and r[0][1]<=44,f'after a shot the stick walks at frame 40 {r}')
    await charge(80); await b(off=('triangle',)); r=await follow(1.2); check(1508 in names(r) and names(r)[-1]==1501,f'without it the hunter aims {r}')
    await charge(80); await b(off=('triangle',)); await until((1508,),10); await b('triangle'); r=await follow(1.2); check(1518 in names(r),f'triangle: the charge out of a shot {r}')
    await rest(); await b('circle'); await asyncio.sleep(.07); await b(off=('circle',)); await until((1513,),38); await b('circle'); await asyncio.sleep(.07); await b(off=('circle',)); r=await follow(2.2)
    check(names(r)[:2]==[1513,1514] and r[0][1]<=44,f'circle twice: the second blow starts at once {r}')
    await rest(); await b('triangle'); await until((CHARGE,),60); await b(off=('triangle',)); r=await follow(.8); check(names(r)[:2]==[CHARGE,1508],f'triangle let go: the shot {r}')
    await rest(); await b('cross'); await asyncio.sleep(.1); await b(off=('cross',)); r=await follow(1); check((r[0][0]<1400),f'cross rolls {r}'); await rest()
    return bad
COATING=0x82
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
