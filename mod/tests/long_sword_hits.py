# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The levels of the long sword (mod/src/long_sword.c): the spirit roundslash hits a Popo. About a minute.
    uv run mod/tests/long_sword_hits.py <port> [folder for pictures]
Start from the save state `popo` of this build (mod/play.sh states; mod/tests/hits.sh does all). Its hunter has a Switch Axe and gets the type and the motions of a long sword."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await current(g); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,7,15,3404)
    await g.press('circle'); await asyncio.sleep(1)
    async def level(): return struct.unpack('<BBh',await g.rd(x+0x7C4,4))
    async def attack(): return struct.unpack('<H',await g.rd(x+0x420,2))[0]
    async def draw():
        if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(2.6)
        await g.wr(x+0x1140,struct.pack('<h',100)); await g.wr(x+0x610,bytes(2))
    plain=await attack(); more=[]; low=plain
    for n in (1,2,3,3):
        for _ in range(3): # the Popo can push the hunter
            await draw(); before=(await level())[0]; m,lost=await popo.attack('rtrigger','rtrigger@62','rtrigger@46','rtrigger*8@96',way=230); l=await level()
            if m[-1:]==[1409] and any(k==1409 for k,_ in lost): break
        await asyncio.sleep(.3); a=await attack(); more.append(a)
        check(l[0]==n,f'hit with the roundslash: level {before} to {l[0]}, {l[2]/30:.0f} seconds; attack {plain} to {a}; damage {[(hex(k-1400),d) for k,d in lost]}')
        if len(sys.argv)>2: await g.shot(f'{sys.argv[2]}/level{n}.png')
    check(more==[int(plain*k) for k in (1.05,1.1001,1.2001,1.2001)],f'the attack grows by 1.05, 1.1, 1.2: {plain} to {more}')
    for n in (2,1,0):
        await g.wr(x+0x7C6,struct.pack('<h',5)); await asyncio.sleep(.6); l=await level(); check(l[0]==n and l[2]>=0,f'the time is over: level {l[0]}, {l[2]/30:.0f} seconds')
    check(await attack()==plain,'the attack is the old one again')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
