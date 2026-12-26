# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The sword and shield of Portable 3rd (mod/src/sword_shield.c) against a Popo: every move hits with the power of P3, the blade bounces off,
and R and square after the jump slash drink a potion. A minute.
    uv run mod/tests/sword_shield_hits.py <port>
Start from the save state `popo`. Its hunter has a Switch Axe and gets the type and the motions of a sword and shield."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
# slot of the motion: powers of its blows in P3
POWER={0x1A:[14],0x1B:[13],3:[10,20],0x12:[8],0x13:[14],0x14:[21],0x15:[17],0x19:[17],0x1C:[14],0x10:[14],5:[24]}
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,4,150,3401)
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    async def ready():
        for _ in range(3):
            if await g.u32(x+0x410)&8: break
            await g.press('triangle'); await asyncio.sleep(2)
        await g.wr(x+0x55A,struct.pack('<h',600)); await g.wr(x+0x5F2,b'\3') # stamina; the sword stays sharp
    made={}
    async def hits(name,b,want,way=110,first=False):
        """each motion of `want` (slots) makes all its blows; first: in the first try"""
        for k in range(1 if first else 5): # the Popo can push the hunter, the shield is short
            await ready(); got,lost=await popo.attack(*b,way=way+(0,-20,20,-40,40)[k]); n={m:[d for j,d in lost if j==1400+m] for m in want}
            if all(len(n[k])==len(POWER[k]) for k in want): break
        ok=all(len(n[k])==len(POWER[k]) for k in want); check(ok,f"{name}: { {hex(k):v for k,v in n.items()} }, motions {[hex(m-1400) for m in got]}")
        if ok: made.update(n)
    for _ in range(4): await hits('the same slash again, first try',('triangle',),(0x1A,),first=True) # +0x33D, see CLAUDE.md
    await hits('triangle, three times',('triangle','-@8','triangle@16','-@6','triangle@14'),(0x1A,0x1B,3),way=140)
    await hits('circle, twice',('circle','-@8','circle@20'),(0x14,0x15),way=120)
    await hits('both',('triangle+circle',),(0x19,),way=250); await hits('jump, lunge',('triangle+circle','circle@40'),(0x1C,),way=150)
    await hits('SELECT',('select',),(5,),way=200)
    # shield: the stick turns the hunter, so it is held to the Popo
    await hits('shield',('up+circle',),(0x12,),way=110); await hits('shield again, the hunter goes 60 on',('up+circle','circle@16'),(0x13,),way=210)
    # the late part of a swing is weaker (bytes 21, 22 of a row): without that the damage must follow the powers
    rows=await g.u32(ours('sword_shield'))
    for k in range(15): await g.wr(rows+24*k+21,b'\0\x14')
    made.clear(); await hits('full strength: triangles',('triangle','-@8','triangle@16','-@6','triangle@14'),(0x1A,0x1B,3),way=140); await hits('circles',('circle','-@8','circle@20'),(0x14,0x15),way=170)
    await hits('shield',('up+circle',),(0x12,),way=110); await hits('shield again',('up+circle','circle@16'),(0x13,),way=210); await hits('SELECT',('select',),(5,),way=170); await hits('jump, lunge',('triangle+circle','circle@40'),(0x19,0x1C),way=150)
    pair=[(hex(k),d,p) for k,v in made.items() for d,p in zip(v,POWER[k])]; r=[d/p for _,d,p in pair]
    check(len(pair)==11 and max(r)<1.35*min(r),f'damage in proportion to the powers of P3, {min(r):.2f} to {max(r):.2f} of them: {pair}')
    # the item
    gs=await g.u32(0x89CC438); await ready(); await g.wr(gs+0x6AEA6,struct.pack('<Hh',7,10)+bytes(96)); await g.wr(x+0x648,b'\0\0'); await g.wr(x+0x2E4,struct.pack('<h',40)); await asyncio.sleep(.4)
    await g.wr(popo.o+0x200,struct.pack('<3f',popo.p[0]+3000,popo.p[1],popo.p[2]))
    seen=[]
    async def look(m,t):
        a=(await g.rd(x+0x298,2)).hex()
        if a not in seen[-1:]: seen.append(a)
    await g.ask('input.buttons.send',buttons={'triangle':True,'circle':True}); await asyncio.sleep(.08); await g.ask('input.buttons.send',buttons={'triangle':False,'circle':False})
    for t in range(200):
        await look(0,0); f0,=struct.unpack('<f',await g.rd(x+0x90,4)); m,=struct.unpack('<H',await g.rd(x+0x324,2))
        if m==1400+0x19 and f0>=30: break
        await asyncio.sleep(.01)
    await g.ask('input.buttons.send',buttons={'rtrigger':True}); await asyncio.sleep(.05); await g.ask('input.buttons.send',buttons={'square':True}); await asyncio.sleep(.15); await g.ask('input.buttons.send',buttons={'rtrigger':False,'square':False})
    for t in range(350): await look(0,0); await asyncio.sleep(.01)
    h,=struct.unpack('<h',await g.rd(x+0x2E4,2)); n,=struct.unpack('<h',await g.rd(gs+0x6AEA8,2)); drawn=await g.u32(x+0x410)&8
    check('0058' in seen and h>40 and n==9 and drawn,f'jump slash, R and square: potion with the sword in the hand; health 40 to {h}, {n} left, actions {seen}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
