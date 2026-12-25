# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets"]
# ///
"""MOD_FREE_TOOLS: the label above the hunter and what the buttons do, at spots that the test puts under the hunter.
    mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/ppsspp-test/states/quest.ppst"     # prints: pid port
    uv run mod/tests/free_tools.py <port> [folder for pictures]"""
import sys,asyncio,time; from drive import *
BUTTON={'square':'□','circle':'○'}
async def f(g):
    await patch(g,True)
    gs=await g.u32(0x89CC438); m=await g.me(); q=await g.u32(0x8A62C7C); table=await g.u32(q+0x60); off=await g.u32(table+4)
    await g.wr(table,struct.pack('<I',off)); spot=off+await g.u32(q+0x50); home=await g.pos(); bad=0; n=0
    # the points of the area (func_09AA6A18): a small function of the area's module returns the object with their list
    o=await g.u32(await g.u32(0x9A4F060)); fn=await g.u32(await g.u32(o)+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12))
    area=((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]; pts=await g.u32(area+0x10); print('points of the area at',hex(pts),'number',(await g.rd(area+0x3E,1))[0])
    old_point=await g.rd(pts,24) if pts else None
    async def case(name,want_text,want_action,kind=0,left=20,item=(0,0),button='circle',before=None,fish=False,on=None):
        nonlocal bad,n
        t=time.time()
        while time.time()-t<6 and ((await g.rd(m+0x298,2))!=b'\0\0'): await asyncio.sleep(.1)
        for at in (0x200,0x210): await g.wr(m+at,struct.pack('<3f',*home))
        await g.wr(spot,struct.pack('<4f4H',home[0]+50 if kind or on else 0,home[1],home[2],300,0,left,kind,20))
        if pts: await g.wr(pts,struct.pack('<BxHffffH',0,0x17,home[0],home[1],home[2],300,0x4000) if fish else old_point)
        await g.wr(gs+0x6AEA6,struct.pack('<Hh',*item)+bytes(96)); await g.wr(m+0x648,b'\0\0'); await g.wr(m+0x2E4,struct.pack('<h',60)); await asyncio.sleep(.35)
        if before: await before()
        p=await g.u32(m+0x7BC); text=(await g.rd(p+4,12)).split(b'\0')[0].decode('latin1') if p else ''
        if len(sys.argv)>2: n+=1; await g.shot(f'{sys.argv[2]}/{n:02}.png')
        act=set()
        if button:
            await g.press(button,3); t=time.time()
            while time.time()-t<(3.2 if kind or fish else 1.8):
                a=await g.rd(m+0x298,2)
                if a[0]==0: act.add(a[1])
                await asyncio.sleep(.01)
        bag=[x for x in struct.iter_unpack('<Hh',await g.rd(gs+0x6AEA6,100)) if x[0]]
        ok=text==want_text and (want_action is None or want_action in act); bad+=not ok
        print('ok  ' if ok else 'BAD ','%-40s'%name,'prompt %-12r'%text,BUTTON.get(button,'-'),'actions',' '.join('%x'%x for x in sorted(act)),'bag',bag,flush=True)
    await case('no spot, empty bag','',None)
    await case('no spot, potion: is drunk','',0x58,item=(7,10),button='square')
    await case('ore, empty bag','Mine',0x51,3)
    await case('ore, square, potion: is drunk','Mine',0x58,3,item=(7,10),button='square')
    await case('ore, circle, potion: stays','Mine',0x51,3,item=(7,10))
    await case('ore, old pickaxe: does not break','Mine',0x51,3,item=(0x90,1))
    await case('ore used up, square: potion is drunk','',0x58,3,left=0,item=(7,10),button='square')
    await case('bugs, empty bag','Catch Bugs',0x52,4)
    await case('bugs, square, potion: is drunk','Catch Bugs',0x58,4,item=(7,10),button='square')
    await case('plants, circle: as always','',0x47,0,on=True)
    if pts:
        await case('fishing, potion selected: stays','Fish',0x4F,fish=True,item=(7,10))
        await asyncio.sleep(1); await g.press('cross',4); await asyncio.sleep(3)
    async def hold_l(): await g.ws.send(json.dumps({"event":"input.buttons.press","button":"ltrigger","duration":60})); await asyncio.sleep(.5)
    await case('ore, choosing an item with L','',None,3,item=(7,10),button=None,before=hold_l); await asyncio.sleep(2)
    async def draw(): await g.press('triangle',4); await asyncio.sleep(1.5)
    await case('ore, weapon in hand','',None,3,item=(7,10),button=None,before=draw)
    print('wrong:',bad)
if __name__=='__main__': asyncio.run(run(f,sys.argv[1]))
