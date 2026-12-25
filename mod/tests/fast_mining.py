# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets"]
# ///
"""MOD_FAST_MINING: one swing of the pickaxe, with the original code and with ours, without and with quick presses.
    mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/ppsspp-test/states/quest.ppst"     # prints: pid port
    uv run mod/tests/fast_mining.py <port>
The first area has no ore, so the test lends it the spots of area 1 and moves one to the hunter.
Expected: without presses the same frames for old and new; with presses only `new` is shorter; one ore a swing.
The original mines with square (a pickaxe selected), ours with circle."""
import sys,asyncio,time; from drive import *
new,old=True,False
async def f(g):
    gs=await g.u32(0x89CC438); m=await g.me(); q=await g.u32(0x8A62C7C); table=await g.u32(q+0x60); spot=await g.u32(table+4)
    await g.wr(table,struct.pack('<I',spot)); spot+=await g.u32(q+0x50)
    async def case(name,src,every,swings=1):
        await patch(g,src)
        while (await g.rd(m+0x299,1))[0]==0x51: await asyncio.sleep(.1) # a swing left from the case before
        await asyncio.sleep(.3); p=await g.pos()
        await g.wr(spot,struct.pack('<4f4H',p[0]+60,p[1],p[2],300,0,20,3,20))
        await g.wr(gs+0x6AEA6,struct.pack('<Hh',0x91,10)+bytes(96)); await g.wr(m+0x648,b'\0\0'); await asyncio.sleep(.2)
        t=time.time(); start=ore=None; ends=[]; nxt=0; top=0; pressed=0; prev=0; presses=0
        while time.time()-t<(4.5 if swings==1 else 9):
            now=time.time()-t
            if now>=nxt and (start is None or every): await g.ws.send(json.dumps({"event":"input.buttons.press","button":"circle" if src else "square","duration":2})); nxt=now+(every or 1); presses+=1
            r=await g.rd(m,0x6A0); frame=await g.u32(gs+0x1C); act=r[0x299]; b=struct.unpack_from('<I',r,0x484)[0]
            if b&0xF000: pressed|=b&0xF000
            if act==0x51:
                if start is None or prev!=0x51: start=frame if start is None else start
                top=max(top,struct.unpack_from('<f',r,0x94)[0])
                if ore is None and r[0x1D6]: ore=frame-start
            elif prev==0x51:
                ends.append(frame-start)
                if len(ends)>=swings: break
            prev=act; await asyncio.sleep(.002)
        await asyncio.sleep(.3); bag=[x for x in struct.iter_unpack('<Hh',await g.rd(gs+0x6AEA6,100)) if x[0]]
        print('%-26s'%name,'ore after',ore,'frames, free after',ends,'speed up to %.1f, presses %d, buttons %x, bag'%(top,presses,pressed),bag,flush=True)
    await case('old, one press',old,0)
    await case('new, one press',new,0)
    await case('old, 5 presses a second',old,.2)
    await case('new, 5 presses a second',new,.2)
    await case('new, 8 presses a second',new,.125)
    await case('new, 3 presses a second',new,.33)
    await case('old, 5 a second, 3 swings',old,.2,3)
    await case('new, 5 a second, 3 swings',new,.2,3)
if __name__=='__main__': asyncio.run(run(f,sys.argv[1]))
