# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""The save states of the tests, made with the build that runs: axe_village, axe_quest, popo. Called by `mod/play.sh states`.
    PROFILE=ppsspp-box mod/ppsspp-test.sh build/mhfu-mod.iso      # from the start of the game, not from a state: prints pid and port
    uv run mod/tests/make_states.py <port> <folder>
The hunter is the one of the game save of the test profile (Continue), who wears the Switch Axe. All goes by buttons, only the ways are short."""
import sys,asyncio; from village import *
async def f(g):
    out=pathlib.Path(sys.argv[2]); out.mkdir(parents=True,exist_ok=True); v=await Village().start(g); t=v.now()
    def done(n,text): print('ok  ',n,text,f'({v.now()-t:.0f} s)',flush=True)
    async def save(n): await v.speed(100); await asyncio.sleep(1); await v.save(out/f'{n}.ppst'); await v.speed(300)
    await v.speed(300); await v.load(); await save('axe_village'); done('axe_village','at the entrance of the village')
    await v.take(); x=await v.leave(); assert (await g.rd(x+0x1E8,1))[0]==11,'the hunter has no Switch Axe'
    await v.exit(99); m=await monsters(g,x); assert len(m)>=3,f'{len(m)} Popo'
    await v.put(10000,264,9380); await asyncio.sleep(.6); await g.press('start',6); await asyncio.sleep(.5); await save('popo'); done('popo',f'{len(m)} Popo in area {await v.area()}, the menu is open')
    await g.press('circle',6); await asyncio.sleep(.5)
    # potions, and a place next to a Popo: it walks on, so at normal speed and at the last moment
    await v.speed(100); await g.wr(await v.gs()+0x6AEA6,struct.pack('<4H',8,10,7,10))
    async def beside():
        p=max([struct.unpack('<3f',await g.rd(k+0x200,12)) for k in m]); q=(p[0]-590,p[1]+20,p[2]-350) # the one that is farthest from the lake, where the bugs are
        await v.put(*q,int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF); await asyncio.sleep(.6); await g.press('ltrigger',4); await asyncio.sleep(.5)
        here=await g.pos(); return min([math.dist(here,struct.unpack('<3f',await g.rd(k+0x200,12))) for k in m])<900 and not await g.u32(x+0x7BC) # no prompt here
    await v.until(beside,15,.3,'a place next to a Popo'); await v.save(out/'axe_quest.ppst'); done('axe_quest','next to a Popo, 10 potions of each kind')
if __name__=='__main__': asyncio.run(run(f,sys.argv[1]))
