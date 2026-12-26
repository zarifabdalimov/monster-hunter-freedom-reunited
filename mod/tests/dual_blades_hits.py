# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The dual blades of Portable 3rd (mod/src/dual_blades.c) against a Popo: every move hits, and the demon gauge fills in demon mode only.
    uv run mod/tests/dual_blades_hits.py <port>
Start from the save state `popo` of this build (mod/play.sh states; mod/tests/hits.sh does all). Its hunter has a Switch Axe and gets the type and the motions of dual blades."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await current(g); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,6,220,3403)
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    s16=lambda b: struct.unpack('<h',b)[0]; gauge=lambda: g.rd(x+0x1140,2); arch=lambda: g.rd(x+0x7C4,1)
    async def mode(d,a,v):
        if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
        f=await g.u32(x+0x410); await g.wr(x+0x410,struct.pack('<I',f&~0x10|0x10*d)); await g.wr(x+0x1140,struct.pack('<h',v)); await g.wr(x+0x7C4,bytes([a,0])); await g.wr(x+0x55A,struct.pack('<h',600))
    async def hits(name,b,want,m=(0,0,0),way=110):
        """every motion of `want` (P3 1:xx) loses the Popo so many times health, at least"""
        for _ in range(4): # the Popo can push the hunter
            await mode(*m); got,lost=await popo.attack(*b,way=way); seen=[hex(m-1431) for m in got]; n={k:[d for j,d in lost if j==1431+k] for k in want}
            if all(len(n[k])>=want[k] for k in want): break
        check(all(len(n[k])>=want[k] for k in want),f"{name}: { {hex(k):v for k,v in n.items()} }, motions {seen}"); return s16(await gauge()),(await arch())[0]
    n=[] # a hit must not spoil the next attack (it did: +0x33D stays set until the next blow), so no second try here
    for _ in range(4): await mode(0,0,0); n.append(len((await popo.attack('triangle',way=110))[1]))
    check(n==[2]*4,f'the same slash four times, hits: {n}')
    r=await hits('triangle, three times',('triangle','triangle@34','-@8','triangle@36'),{1:2,2:2,3:2}); check(r==(0,0),f'without demon mode the gauge stays empty {r}')
    await hits('circles',('circle','-@8','circle@44'),{0xD:2,9:2}); await hits('both',('triangle+circle',),{4:2})
    r=await hits('demon mode: triangle, twice',('triangle','triangle@66'),{0x12:2,0xE:3},m=(1,0,0)); check(20<=r[0]<100 and r[1]==0,f'the gauge fills {r}')
    r=await hits('demon dance',('triangle+circle',),{0xB:6},m=(1,0,60)); check(r[1]==1,f'a full gauge starts archdemon mode {r}')
    r=await hits('archdemon: triangle, short dance',('triangle','triangle+circle@36'),{1:2,0xB:3},m=(0,1,100)); check(70<=r[0]<=80,f'its hits do not fill the gauge {r}')
    await hits('archdemon: circles',('circle','circle@44'),{7:2,9:2},m=(0,1,100))
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
