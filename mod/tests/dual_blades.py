# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The dual blades of Portable 3rd (mod/src/dual_blades.c) in the training quest: every combo in its three modes. Two minutes.
    uv run mod/tests/dual_blades.py <port> [folder for pictures]
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
RECORD=220
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g)
    check((await g.rd(x+0x1E8,1))[0]==6,'the hunter has dual blades')
    n=lambda *m: [1431+k for k in m]; show=lambda m: [hex(k-1431) if k>1431 else 'old %x'%(k-1400) for k in m]
    out=sys.argv[2] if len(sys.argv)>2 else None; shots={}; import functools; go=functools.partial(moves,home=await g.pos())
    def film(name,motion,frames):
        async def look(m,t):
            for a in frames if out else ():
                if m==motion and a<=t<a+8 and (name,a) not in shots: shots[name,a]=1; await g.shot(f'{out}/{name}_{a:03}.png'); break
        return look
    demon=lambda: g.u32(x+0x410); s16=lambda b: struct.unpack('<h',b)[0]
    async def mode(d,arch,gauge): # full stamina, too
        v=await demon(); await g.wr(x+0x410,struct.pack('<I',v&~0x10|0x10*d)); await g.wr(x+0x1140,struct.pack('<h',gauge)); await g.wr(x+0x7C4,bytes([arch,0])); await g.wr(x+0x55A,struct.pack('<h',600))
    async def combo(want,*b,m=(0,0,0),**k):
        await mode(*m); got,d,a=await go(g,x,*b,**k); check(got==n(*want),f"{' '.join(b)}: {show(got)}{'' if got==n(*want) else ', not '+str([hex(w) for w in want])}, {d:.0f} away"); return d
    await g.press('triangle'); await asyncio.sleep(2.6)
    await combo((1,2,3,0xD),'triangle','triangle@34','-@8','triangle@36','-@8','circle@76')
    await combo((0xC,0x11,8),'left+circle','circle@44'); await combo((0xD,0x10,9),'circle','circle@44')
    if out: await mode(0,0,0); await go(g,x,'circle',look=film('turn',1431+0xD,range(0,60,8))) # a picture stops the game: no second button
    await combo((4,0xA,1),'triangle+circle','triangle@44','triangle@32'); await combo((0xD,4),'circle','triangle@44')
    D=(1,0,0); A=(0,1,100)
    await combo((0x12,0xE),'triangle','triangle@66',m=D,look=film('fury2',1431+0xE,range(0,160,16))); await combo((7,9,4),'circle','-@28','triangle@6',m=D)
    await combo((6,8),'left+circle',m=D)
    sharp=await g.rd(x+0x5F2,1); await mode(*D); got,d,a=await go(g,x,'triangle+circle',look=film('demon',1431+0xB,range(0,130,10))); check(got==n(0xB),f'demon dance {show(got)}')
    await g.wr(x+0x5F2,b'\1'); await mode(*D); got,d,a=await go(g,x,'triangle+circle'); check(got==[1431+0xB,1412],f'blunt blades break it off {show(got)}'); await g.wr(x+0x5F2,sharp)
    await combo((1,0x13,0xB),'triangle','triangle+circle@36',m=A,look=film('dance',1431+0xB,range(80,170,10))); v=s16(await g.rd(x+0x1140,2)); check(76<=v<=80,f'the short dance costs 20 of the gauge, {v} left')
    await combo((0xD,7,9),'circle','circle@44',m=A); v=s16(await g.rd(x+0x1140,2)); check(84<=v<=88,f'the spin costs 12, {v} left')
    for side,way in (('up',0x14),('left',0x16),('right',0x15)): await combo((1,way),'triangle',f'{side}+cross@30',m=A,look=film('dash_'+side,1431+way,range(0,40,6)))
    await combo((1,0x14,0xA),'triangle','cross@30','triangle@28',m=A); await combo((1,),'triangle','cross@40')
    await mode(0,1,3); await asyncio.sleep(4.6); check((await g.rd(x+0x7C4,1))[0]==0 and await g.rd(x+0x1140,2)==b'\0\0','archdemon mode ends with the gauge')
    await mode(0,0,0); await g.press('rtrigger'); await asyncio.sleep(1); check(await demon()&0x10,'R: demon mode'); await asyncio.sleep(2)
    await g.press('rtrigger'); await asyncio.sleep(2); check(not await demon()&0x10,'R again: it ends')
    if out: await mode(0,1,70); await asyncio.sleep(.3); await g.shot(f'{out}/gauge.png')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
