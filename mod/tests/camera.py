# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The camera at any height (mod/src/camera.c): it moves while up or down is held, stays where it was let go, reaches the five views of the game and more.
    uv run mod/tests/camera.py <port> [folder for pictures]      half a minute
Start from `popo` of this build (mod/play.sh states). The village has a camera of its own, without heights: nothing of ours runs there."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    bad=0; out=sys.argv[2] if len(sys.argv)>2 else None; x=await g.me()
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await current(g),'a state of another build'; place=ours('camera_place'); cam=await g.u32(0x89CBBE4); option=await g.u32(0x89CC438)+0x6ADE1
    await g.press('circle'); await asyncio.sleep(1) # the menu is open in this state
    async def look():
        r=await g.rd(cam+0xB0,0x20); e=struct.unpack_from('<3f',r); t=struct.unpack_from('<3f',r,16); return math.degrees(math.atan2(e[1]-t[1],math.hypot(e[0]-t[0],e[2]-t[2])))
    async def at(): return struct.unpack('<f',await g.rd(place,4))[0],(await g.rd(cam+0x14,1))[0]
    async def hold(b,s): await g.ask('input.buttons.send',buttons={b:True}); await asyncio.sleep(s); await g.ask('input.buttons.send',buttons={b:False}); await asyncio.sleep(.1)
    async def goto(v,view): await g.wr(cam+0x14,bytes([view])); await asyncio.sleep(.1); await g.wr(place,struct.pack('<f',v)); await asyncio.sleep(1.2)
    invert=await g.rd(option,1); await g.wr(option,bytes(1))
    await hold('up',3); await asyncio.sleep(1); low=await look(); p,n=await at(); check(p==5 and n==4,f'up held: the lowest place {p:.2f}, view {n}, looks {-low:.0f} degrees up')
    if out: await g.shot(f'{out}/low.png')
    seen=[]
    for k in range(12):
        await hold('down',.2); await asyncio.sleep(1); a=await look(); p,n=await at(); seen.append((round(p,2),n,round(a,1)))
        if p==-1: break
    print('    ',seen); a=[s[2] for s in seen]
    check(all(x<=y+.6 for x,y in zip(a,a[1:])),'each press of down brings it higher'); check(max(y-x for x,y in zip([low]+a,a))<20,'in small steps')
    check(len(set(s[0] for s in seen))>=7,f'{len(seen)} places from one end to the other')
    await hold('down',3); await asyncio.sleep(1); high=await look(); p,n=await at(); check(p==-1 and n==0,f'down held: the highest place {p:.2f}, view {n}, looks {high:.0f} degrees down')
    if out: await g.shot(f'{out}/high.png')
    await hold('up',.4); p,_=await at(); await asyncio.sleep(1.5); a=await look(); await asyncio.sleep(1); q,_=await at(); b=await look(); check(p==q and abs(a-b)<.5,f'let go, it stays: place {p:.2f}, {b:.1f} degrees')
    for v in range(5):
        await goto(v,v); p,n=await at(); print(f'     view {v} of the game: {await look():.1f} degrees'); check(p==v and n==v,f'place {v} is view {v}')
        if out: await g.shot(f'{out}/{v}.png')
    await g.wr(cam+0x14,bytes([1])); await asyncio.sleep(.2); check((await at())[0]==1,'a view that the game chooses is taken')
    await goto(2,2); await g.wr(option,b'\1'); await hold('up',.4); p,_=await at(); await g.wr(option,invert); check(p<2,f'the option turns it round: up brings it higher, {p:.2f}')
    await goto(1.6,2); before=await look() # through an exit of the area, found as in goto_ore.py
    area=lambda: g.rd(x+0x29A,2); here=await area(); fn=await g.u32(await g.u32(await g.u32(await g.u32(0x9A4F060)))+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12))
    module=((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]; _,ex,ey,ez,_,height=struct.unpack('<I5f',await g.rd(await g.u32(module+0x30),24))
    for _ in range(25):
        if await area()!=here: break
        for to in (0x200,0x210): await g.wr(x+to,struct.pack('<3f',ex,ey+min(height,1000),ez))
        await asyncio.sleep(.8)
    await asyncio.sleep(6); p,n=await at(); a=await look(); check(await area()!=here and abs(p-1.6)<.01,f'another area ({struct.unpack('<H',await area())[0]}) keeps the height: {p:.2f}, {before:.1f} and {a:.1f} degrees')
    if out: await g.shot(f'{out}/area.png')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
