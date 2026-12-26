# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The great sword of Portable 3rd (mod/src/great_sword.c) against a Popo: damage of the side blow and of the strong charge.
    uv run mod/tests/great_sword_hits.py <port>
Start from the save state `popo` of this build (mod/play.sh states; mod/tests/hits.sh does all). Its hunter has a Switch Axe and gets the type and the motions of a great sword."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await current(g); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,0,1,3397)
    await g.press('circle'); await asyncio.sleep(1); got={}
    for name,motion,b in (('slash',0x1C,('triangle',)),('side blow',0x20,('triangle','triangle@60')),
                          *((f'strong {n}',0x23,('triangle','triangle@60','-@8',f'up+triangle~{h}@60')) for n,h in ((0,.1),(1,1.7),(2,2.5),(3,3.6)))):
        for _ in range(4): # the Popo can push the hunter
            if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
            m,lost=await popo.attack(*b,way=260 if 'strong' in name else 200); hit=[d for k,d in lost if k==1400+motion]
            if hit: break
        got[name]=max(hit,default=0); check(hit!=[],f'{name}: {[(hex(k-1400),d) for k,d in lost]}')
    s=[got[f'strong {n}'] for n in range(4)]; check(0<got['side blow']<got['slash']<=s[0]<s[1]<s[2]<s[3],f'side blow < slash < strong charges {s}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
