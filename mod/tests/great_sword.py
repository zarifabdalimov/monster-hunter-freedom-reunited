# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The moves of Portable 3rd for the great sword (mod/src/great_sword.c) in the training quest. About a minute.
    uv run mod/tests/great_sword.py <port> [folder for pictures]
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
RECORD=1
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g)
    check((await g.rd(x+0x1E8,1))[0]==0 and (await g.rd(x+0x534,2))!=b'\0\0','the hunter has a great sword')
    n=lambda *m: [1400+k for k in m]; show=lambda m: [hex(k-1400) for k in m]
    out=sys.argv[2] if len(sys.argv)>2 else None; shots={}; import functools; go=functools.partial(moves,home=await g.pos())
    top=0
    def film(name,motion,frames):
        async def look(m,t):
            nonlocal top; top=max(top,(await g.rd(x+0x60E,1))[0])
            for a in frames if out else ():
                if m==motion and a<=t<a+8 and (name,a) not in shots: shots[name,a]=1; await g.shot(f'{out}/{name}_{a:03}.png'); break
        return look
    await g.press('triangle'); await asyncio.sleep(2.6)
    A=('triangle','triangle@60','-@8') # a charged slash, the side blow
    m,d,a=await go(g,x,*A,look=film('blow',1432,range(0,120,12))); check(m==n(1,0x1C,0x20),f'side blow after the slash {show(m)}')
    m,d,a=await go(g,x,*A,'triangle@60'); check(m==n(1,0x1C,0x20,0x28,1,0x1C),f'triangle: a charge as usual {show(m)}')
    for b,want in (('triangle+circle',(0x24,7)),('right+triangle+circle',(0x26,7)),('circle',(0x25,6)),('left+circle',(0x27,6))):
        m,d,a=await go(g,x,*A,b+'@60'); check(m==n(1,0x1C,0x20,*want),f'{b}: {show(m)}')
    for hold,level in ((.1,0),(1.7,1),(2.5,2),(3.6,3)):
        top=0; m,d,a=await go(g,x,*A,f'up+triangle~{hold}@60',look=film('',0,()))
        check(m==n(1,0x1C,0x20,0x21,0x23) and top==level,f'strong charge for {hold} s: {show(m)}, level {top}')
    if out: # a picture stops the game while the button is held
        await go(g,x,*A,'up+triangle~6@60',look=film('charge',1433,range(0,120,16))); await go(g,x,*A,'up+triangle~3.6@60',look=film('slash',1435,range(0,190,16)))
    m,d,a=await go(g,x,'triangle~3','circle@60'); check(m==n(1,0x1C,0x11,6),f'the old moves: slash, rising slash {show(m)}')
    m,d,a=await go(g,x,'select',look=film('kick',1409,range(0,80,8))); check(m==n(9),f'kick {show(m)}')
    m,d,a=await go(g,x,'select','triangle@28'); check(m==n(9,0x22,0x20),f'side blow after the kick {show(m)}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
