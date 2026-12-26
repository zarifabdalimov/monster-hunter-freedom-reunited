# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The moves of Portable 3rd for the long sword (mod/src/long_sword.c) in the training quest. About a minute.
    uv run mod/tests/long_sword.py <port> [folder for pictures]
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
RECORD=13 # an iron sword of the game
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g)
    check((await g.rd(x+0x1E8,1))[0]==7,'the hunter has a long sword')
    n=lambda *m: [1400+k for k in m]; show=lambda m: [hex(k-1400) for k in m]
    async def full(v=100): await g.wr(x+0x1140,struct.pack('<h',v)); await g.wr(x+0x610,bytes(2))
    level=lambda: g.rd(x+0x7C4,1); drawn=lambda: g.u32(x+0x410); gauge=lambda: g.rd(x+0x1140,2)
    out=sys.argv[2] if len(sys.argv)>2 else None; shots={}
    def film(name,motion,frames):
        async def look(m,t):
            for a in frames:
                if m==motion and a<=t<a+14 and (name,a) not in shots: shots[name,a]=1; await g.shot(f'{out}/{name}_{a:03}.png'); break
        return look if out else None
    import functools; go=functools.partial(moves,home=await g.pos())
    await g.press('triangle'); await asyncio.sleep(2.6)
    S=('rtrigger','rtrigger@48','rtrigger@36','rtrigger@112') # the three spirit slashes, then ours
    await full(); m,d,a=await go(g,x,*S,look=film('round',1409,range(0,150,12)))
    check(m==n(4,6,8,9),f'spirit slashes, then the roundslash {show(m)}, {d:.0f} away')
    check(await drawn()&8==0,'the sword is sheathed afterwards')
    check((await level())[0]==0,'no level without a hit')
    await g.press('triangle'); await asyncio.sleep(2.6)
    await full(); m,d,a=await go(g,x,*S[:3],'cross@112'); check(9+1400 not in m,f'no roundslash without R {show(m)}')
    async def low(m,t):
        if m==1408 and t<90: await g.wr(x+0x1140,struct.pack('<h',20))
    await full(); m,d,a=await go(g,x,*S,look=low); check(m==n(4,6,8),f'no roundslash with 20 of the gauge {show(m)}')
    angle=lambda: g.u32(x+0x1F4)
    for side,motion in (('left',0xC),('right',0xB)):
        await full(); before=await angle(); look=film(side,1400+motion,range(0,90,10))
        m,d,a=await go(g,x,'triangle',f'{side}+triangle+circle@84',look=look); turn=((await angle())-before+0x8000)%0x10000-0x8000
        check(m[-1]==1400+motion,f'side fade slash {side} {show(m)}: {d:.0f} away to {math.degrees(a):.0f}, looked to {before*360/65536%360:.0f}, turned {turn*360/65536:.0f}')
    m,d,a=await go(g,x,'triangle','triangle+circle@84'); check(m[-1] in n(3,0xA),f'without the stick: back, as before {show(m)}')
    await full(); m,d,a=await go(g,x,'triangle','left+triangle+circle@84','circle@76'); check(m==n(1,0xC,5),f'circle goes on with the thrust {show(m)}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
