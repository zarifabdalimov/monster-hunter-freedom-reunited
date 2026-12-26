# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The sword and shield of Portable 3rd (mod/src/sword_shield.c) in the training quest: every move and what follows it. A minute and a half.
    uv run mod/tests/sword_shield.py <port> [folder for pictures]
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py. The ways are those measured in P3."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
RECORD=464
CUT1,CUT2,CUT3,BASH,BACKFIST,SIDE1,SIDE2,RISE,JUMP,LUNGE,GUARD,SPIN,BOUNCE=0x1A,0x1B,3,0x12,0x13,0x14,0x15,0x18,0x19,0x1C,0x10,5,8
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); x=await school(g); check((await g.rd(x+0x1E8,1))[0]==4,'the hunter has a sword and shield')
    out=sys.argv[2] if len(sys.argv)>2 else None; home=await g.pos(); show=lambda m: ' '.join(f'{k-1400:x}' for k in m); shots=set()
    async def look(m,t):
        for a in range(0,100,8) if out else ():
            if m>1400 and a<=t<a+8 and (m,a) not in shots: shots.add((m,a)); await g.shot(f'{out}/{m-1400:02x}_{a:03}.png'); break
    async def combo(name,want,*b,way=None,to=None):
        for k in range(3): # a press can come late when the machine is busy
            await g.wr(x+0x55A,struct.pack('<h',600)); h=await g.rd(x+0x1F4,2); got,d,a=await moves(g,x,*b,home=home); turn=round(((struct.unpack('<H',await g.rd(x+0x1F4,2))[0]-struct.unpack('<H',h)[0]+0x8000)%0x10000-0x8000)*180/0x8000)
            ok=got==[1400+m for m in want] and (way is None or abs(d-way)<=max(6,way*.05)) and (to is None or abs(turn-to)<8)
            if ok: break
        check(ok,f"{name}: {show(got)}, {d:.0f} away{f', turned {turn}' if to is not None else ''}{'' if ok else f', not '+' '.join(f'{m:x}' for m in want)+f' {way} {to}'}")
    if out:
        await g.press('triangle'); await asyncio.sleep(2.6)
        for b in ('triangle','circle','up+circle','triangle+circle','select'): await moves(g,x,b,look=look,home=home) # a picture stops the game: no second button
        return bad
    await g.press('triangle'); await asyncio.sleep(2.6)
    await combo('triangle, three times',(CUT1,CUT2,CUT3),'triangle','triangle@16','triangle@14',way=318)
    await combo('circle, three times',(SIDE1,SIDE2,SPIN),'circle','circle@20','circle@18',way=262)
    await combo('shield, twice, spin',(BASH,BACKFIST,SPIN),'up+circle','circle@18','circle@32')
    await combo('SELECT',(SPIN,),'select',way=220); await combo('triangle, SELECT',(CUT1,SPIN),'triangle','select@16')
    await combo('triangle, circle with the stick back',(CUT1,SPIN),'triangle','down+circle@16',to=0); await combo('triangle, both',(CUT1,SPIN),'triangle','triangle+circle@16')
    await combo('triangle, circle',(CUT1,SIDE1),'triangle','circle@16'); await combo('triangle, circle with the stick',(CUT1,BASH),'triangle','left+circle@16')
    await combo('circle to the left',(BASH,),'left+circle',to=90)
    await combo('both, lunge, cut',(JUMP,RISE,LUNGE,CUT1),'triangle+circle','triangle@30','-@16','triangle@20',way=490); await combo('both, twice',(JUMP,),'triangle+circle','triangle+circle@34',way=386)
    await combo('roll out of a cut',(CUT1,),'triangle','cross@16')
    await combo('hop, triangle',(CUT1,LUNGE),'triangle','right+cross@16','triangle@33'); await combo('hop, triangle too early',(CUT1,),'triangle','right+cross@16','triangle~.03@14')
    async def guard(b): # keeps R
        await g.wr(x+0x200,struct.pack('<3f',*home)); await asyncio.sleep(.3); await g.ask('input.buttons.send',buttons={'rtrigger':True}); await asyncio.sleep(.9); got,_,_=await moves(g,x,b)
        r=struct.unpack('<H',await g.rd(x+0x324,2))[0]; await g.ask('input.buttons.send',buttons={'rtrigger':False}); await asyncio.sleep(1); return got,r
    got,r=await guard('triangle'); check(got==[1400+LUNGE],f'guard, triangle: {show(got)}'); got,r=await guard('circle'); check(got==[1400+GUARD] and r in (1005,1006),f'guard, circle: {show(got)}, then {r}')
    async def force(group,number):
        await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.2); await g.wr(x+0x298,bytes([group,number])); await g.wr(x+0x1D5,bytes(3)); await g.ws.send('{"event":"cpu.resume"}')
    await force(1,5); got,_,_=await moves(g,x,'triangle@20'); check(got==[1400+BOUNCE,1400+JUMP],f'the blade bounces off, triangle: {show(got)}')
    await g.wr(x+0x200,struct.pack('<3f',*home)); await asyncio.sleep(.4); a=await g.pos(); await force(2,1); await asyncio.sleep(.5); m=struct.unpack('<H',await g.rd(x+0x324,2))[0]; await asyncio.sleep(1.6)
    d=math.dist(a,await g.pos()); check(m==1400+0x1D and 300<d<345,f'a guarded blow: motion {m-1400:x}, pushed {d:.0f}')
    # sheathed, then running and triangle: the draw attack
    await g.press('square'); await asyncio.sleep(2.2); await g.wr(x+0x200,struct.pack('<3f',*home)); await g.stick(0,1); await asyncio.sleep(.8); await g.press('triangle'); await asyncio.sleep(.1); seen=[]
    for _ in range(25):
        m=struct.unpack('<H',await g.rd(x+0x324,2))[0]; m in seen or seen.append(m); await asyncio.sleep(.04)
    await g.stick(0,0); check(1400+0x1E in seen and 1400+JUMP in seen,f'running, triangle: {show(seen)}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
