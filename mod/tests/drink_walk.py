# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets"]
# ///
"""MOD_DRINK_WALK: drink and eat in several situations, with the original code and with ours.
    mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/ppsspp-test/states/quest.ppst"     # prints: pid port
    uv run mod/tests/drink_walk.py <port>
Expected: `old` never moves; `new` moves only with the stick and has no pose (75 or 71) except the bad one, 198.
Food (5a) has the animation of drinking, 196, in `new`.
Each case stops soon after the item: running on for seconds leaves the area and spoils the next cases."""
import sys,asyncio,time,pathlib; from drive import *
R=str(pathlib.Path(__file__).resolve().parents[2])+'/'
new=open(R+'build/mod/overlays/game_task.ovl','rb').read(); old=open(R+'extracted/overlays/game_task.ovl','rb').read()
async def f(g):
    gs=await g.u32(0x89CC438); m=await g.me(); await g.wr(gs+0x6AEA6,struct.pack('<Hh',7,10)); await g.wr(m+0x648,b'\0\0')
    async def case(name,src,plan,first=False,item=7):
        await g.wr(gs+0x6AEA6,struct.pack('<Hh',item,10))
        for a,n in ((0x9aa2f78,0x2b0),(0x9aa4a08,0xf8)): await g.wr(a,src[a-0x9a5f200:a-0x9a5f200+n])
        await g.stick(0,0); await asyncio.sleep(.6); b=struct.pack('<3f',15000,1198,15000); await g.wr(m+0x200,b); await g.wr(m+0x210,b); await g.wr(m+0x2E4,struct.pack('<h',40)); await g.wr(m+0x1F4,struct.pack('<I',0x8000)); await g.wr(m+0x320,b'\0\x80'); await asyncio.sleep(.4)
        if first: await g.stick(*plan[0][1:]); await asyncio.sleep(.5)
        await g.press('square',6); t=time.time(); i=1 if first else 0; ev=[]; last=None; start=None; end=None; pos=None; done=0
        while time.time()-t<(4.8 if item==7 else 9):
            now=time.time()-t
            if i<len(plan) and now>=plan[i][0]: await g.stick(*plan[i][1:]); i+=1
            r=await g.rd(m,0x6A0); h=lambda o:struct.unpack_from('<h',r,o)[0]; x,y,z=struct.unpack_from('<3f',r,0x200); act=r[0x299]; frame=(await g.u32(gs+0x1C))
            if act in(0x58,0x75,0x5a,0x71):
                if start is None: start=frame; pos=(x,z)
                end=frame; p1=(x,z)
            k=(act,h(0x324),h(0x326))
            if k!=last: ev.append('%x:%x/%x'%k); last=k
            hd=h(0x1F4)&0xffff
            if start is not None and act not in(0x58,0x75,0x5a,0x71) and end: 
                done=done or now
                if now>done+.4: break
            await asyncio.sleep(.004)
        await g.stick(0,0)
        print('%-34s'%name,'NOT USED' if start is None else 'frames %d, moved %.0f'%(end-start,math.hypot(p1[0]-pos[0],p1[1]-pos[1])),'hp %d heading %04x |'%(h(0x2E4),hd),' '.join(ev))
    await case('old, stick up',old,[(.15,0,1)])
    await case('new, stick up',new,[(.15,0,1)])
    await case('old, no stick',old,[])
    await case('new, no stick',new,[])
    await case('new, released after 1 s',new,[(.15,0,1),(1.0,0,0)])
    await case('new, turn right after 1 s',new,[(.15,0,1),(1.0,1,0)])
    await case('new, stick half pushed',new,[(.15,0,.5)])
    await case('old, already running',old,[(0,0,1)],True)
    await case('new, already running',new,[(0,0,1)],True)
    for item in (0x2F,0x33):
        await case('old, eat %x, stick up'%item,old,[(.15,0,1)],item=item)
        await case('new, eat %x, stick up'%item,new,[(.15,0,1)],item=item)
    await case('new, eat 2f, no stick',new,[],item=0x2F)
    for i in range(4): await case('new, a4 (good or bad), stick up',new,[(.15,0,1)],item=0xA4)
asyncio.run(run(f,sys.argv[1]))
