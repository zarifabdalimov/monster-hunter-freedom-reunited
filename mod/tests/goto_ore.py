# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets"]
# ///
"""Take the hunter from any area of the Snowy Mountains to a real ore spot of another one, with the current code.
    uv run mod/tests/goto_ore.py <port> [92 or 100] [picture]
The first exit of the area (+0: area it leads to, +4: place, radius, height, +0x24: where the hunter arrives) is pointed
at the ore, then the hunter steps in."""
import sys,asyncio,time; from drive import *
ORE={92:(16300,590,6240),100:(6555,0,6255)}
REAL=((16300,590,6240,200,0,6,3,2),(9550,150,11900,300,1,6,3,3),(10500,150,11400,300,2,255,0,255),(11790,550,6710,300,3,5,0,2)) # list of area 92, which other tests change
async def f(g):
    to_area=int(sys.argv[2]) if len(sys.argv)>2 else 100; x,y,z=ORE[to_area]
    print('current code:',await patch(g,True)); m=await g.me(); gs=await g.u32(0x89CC438); q=await g.u32(0x8A62C7C); t=await g.u32(q+0x60)
    await g.wr(await g.u32(t+4)+await g.u32(q+0x50),b''.join(struct.pack('<4f4H',*r) for r in REAL)); await g.wr(t,bytes(4))
    async def area(): return struct.unpack('<H',await g.rd(m+0x29A,2))[0]
    async def to(*p):
        for a in (0x200,0x210): await g.wr(m+a,struct.pack('<3f',*p))
    async def prompt():
        p=await g.u32(m+0x7BC); return (await g.rd(p+4,12)).split(b'\0')[0].decode() if p else ''
    async def running():
        a=await g.u32(gs+0x1C); await asyncio.sleep(.25); return await g.u32(gs+0x1C)!=a
    here=await area()
    if here==to_area: print('already in area',here)
    else:
        fn=await g.u32(await g.u32(await g.u32(await g.u32(0x9A4F060)))+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12)) # as in free_tools.py
        module=((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]; ex=await g.u32(module+0x30)
        lead,ex_x,ex_y,ex_z,rad,height=struct.unpack('<I5f',await g.rd(ex,24)); print('area',here,'exit to',lead,'at',ex_x,ex_y,ex_z,'radius',rad,'height',height)
        if not(90<lead<110 and 50<rad<3000): print('no exit found'); return
        await g.wr(ex,struct.pack('<I',to_area)); await g.wr(ex+0x24,struct.pack('<3f',x+130,y+20,z)); t0=time.time()
        while await area()==here and time.time()-t0<25:
            if not await running(): await g.press('circle',3); await asyncio.sleep(.4)
            await to(ex_x,ex_y+min(height,1000),ex_z); await asyncio.sleep(.8)
        if await area()!=to_area: print('the exit did not work, area',await area()); return
    print('area',await area()); t0=time.time()
    while time.time()-t0<25: # loading, perhaps a scene
        await asyncio.sleep(.5)
        if await running() and (await g.rd(m+0x298,2))==b'\0\0': break
        await g.press('start',3)
    await asyncio.sleep(1.5); print('arrived at',[round(v) for v in await g.pos()],repr(await prompt()))
    for dx,dz in ((130,0),(-130,0),(0,130),(0,-130),(0,0)):
        if await prompt(): break
        await to(x+dx,y+30,z+dz); await asyncio.sleep(1); print('  tried',dx,dz,[round(v) for v in await g.pos()],repr(await prompt()))
    p=await g.pos(); a=int(math.atan2(x-p[0],z-p[2])/math.tau*65536)&0xFFFF
    await g.wr(m+0x1F4,struct.pack('<I',a)); await g.wr(m+0x320,struct.pack('<H',a)); await g.press('ltrigger',3); await asyncio.sleep(1)
    print('ready:',await area(),[round(v) for v in await g.pos()],repr(await prompt()))
    if len(sys.argv)>3 and sys.argv[3]: await g.shot(sys.argv[3])
    if len(sys.argv)>4: await g.ask('game.state.save',path=sys.argv[4]); await asyncio.sleep(3)
if __name__=='__main__': asyncio.run(run(f,sys.argv[1]))
