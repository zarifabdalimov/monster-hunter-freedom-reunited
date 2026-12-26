# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""Gathering from the floor with one press (mod/src/gather.c), at spots that the test puts under the hunter. A minute.
    uv run mod/tests/gather.py <port> [folder for pictures]
Start from `popo` of this build (mod/play.sh states)."""
import sys,asyncio,time; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
A,B,C,EGG=7,8,9,0x36A # potion (10 at most), mega potion (10), an item; something that is carried in both hands
async def f(g):
    bad=0; out=sys.argv[2] if len(sys.argv)>2 else None
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await current(g),'a state of another build'; gs=await g.u32(0x89CC438); x=await g.me(); ui=await g.u32(0x89CBBEC); await g.press('circle'); await asyncio.sleep(1)
    label,count,rows=(ours(n) for n in ('gather_label','gather_lines','gather_list')); bag=gs+0x6AEA6
    q=await g.u32(0x8A62C7C); base=await g.u32(q+0x50); table=await g.u32(q+0x60); offs=struct.unpack('<8I',await g.rd(table,32)); off=next(o for o in offs if 0<o<0x100000)
    await g.wr(table,struct.pack('<I',off)*8); spot=off+base; drops=await g.u32((await g.u32(0x8A5C464))+base+4)+base; home=await g.pos()
    async def quiet():
        t=time.time()
        while time.time()-t<8 and await g.rd(x+0x298,2)!=b'\0\0': await asyncio.sleep(.1)
    async def left(): return struct.unpack('<H',await g.rd(spot+18,2))[0]
    async def case(name,want,items,n,have=(),kind=0,rest=0,shot=None,action=0x47):
        """the spot gives these (weight, item); want: {item: number in the bag afterwards}"""
        await quiet(); [await g.wr(x+at,struct.pack('<3f',*home)) for at in (0x200,0x210)]
        await g.wr(drops,b''.join(struct.pack('<HH',*i) for i in items)+b'\xff\xff'); await g.wr(bag,b''.join(struct.pack('<Hh',*i) for i in have).ljust(100,b'\0'))
        await g.wr(spot,struct.pack('<4f4H',*home,300,1,n,kind,n)+struct.pack('<4f4H',-1,0,0,0,0,0,0,0)); await asyncio.sleep(.4); before=(await g.rd(label,1))[0]
        if out and shot: await g.shot(f'{out}/{shot}_label.png')
        await g.press('circle',3); acts=set(); t=time.time()
        while time.time()-t<3: acts.add((await g.rd(x+0x298,2))[1]); await asyncio.sleep(.02)
        if out and shot: await g.shot(f'{out}/{shot}_list.png')
        got={i:c for i,c in struct.iter_unpack('<Hh',await g.rd(bag,100)) if i}; k=struct.unpack('<h',await g.rd(count,2))[0]
        shown=[(i,c,bool(w)) for i,c,w in struct.iter_unpack('<HBB',await g.rd(rows,4*k))]; l=await left()
        ok=action in acts and l==rest and (want(got,shown) if want else True) and bool(before)==(kind==0); check(ok,f'{name}: bag {got if len(got)<9 else len(got)}, list {shown}, left {l}, label {bool(before)}')
        return shown
    r=await case('five times two kinds',lambda b,s: sum(b.values())==5==sum(c for _,c,_ in s) and all(b[i]==c for i,c,_ in s),((50,A),(50,B)),5,shot='two')
    check(not (await g.rd(label,1))[0],'nothing left: no label'); await asyncio.sleep(5); check(await g.rd(ours('gather_shown'),2)==b'\0\0','the list goes away')
    await case('a stack that gets full',lambda b,s: b=={A:10} and s==[(A,2,True)],((1,A),),4,have=((A,8),),shot='full')
    await case('a stack that is full',lambda b,s: b=={A:10} and s==[(A,0,True)],((1,A),),3,have=((A,10),))
    await case('sometimes nothing',lambda b,s: b.get(A,0)==sum(c for _,c,_ in s),((1,A),(1,0)),4)
    await case('without end, as a honey nest: until the stack is full',lambda b,s: b=={A:10} and s==[(A,7,True)],((1,A),),255,have=((A,3),),rest=255,shot='endless')
    await case('without end, the stack is full already',lambda b,s: b=={A:10} and s==[(A,0,True)],((1,A),),255,have=((A,10),),rest=255)
    await case('ore: one swing, one item, as before',lambda b,s: b=={A:1},((1,A),),3,kind=3,rest=2,action=0x51)
    await case('an egg: only one, in both hands',lambda b,s: EGG in b,((1,EGG),),3,rest=2,shot='egg'); await asyncio.sleep(2); check((await g.rd(x+0x298,1))[0]==5,'he carries it'); check(not (await g.rd(label,1))[0],'no label meanwhile')
    await g.ask('game.state.load',path=str(ROOT/'build/ppsspp-test/states/popo.ppst')); await asyncio.sleep(2); await g.press('circle'); await asyncio.sleep(1); await g.wr(table,struct.pack('<I',off)*8)
    full=[(i,1) for i in range(0x100,0x118)]
    await quiet(); await case('a full bag: the game asks, the rest stays',lambda b,s: len(b)==24,((1,A),),4,have=full,rest=3,shot='bag'); check((await g.rd(ui+0x52F,1))[0]!=0,'its question is open')
    await g.press('down'); await asyncio.sleep(.5)
    for k in range(6): # Discard
        if not (await g.rd(ui+0x52F,1))[0]: break
        if out: await g.shot(f'{out}/close{k}.png')
        await g.press('cross'); await asyncio.sleep(1)
    check(not (await g.rd(ui+0x52F,1))[0],'and can be closed')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
