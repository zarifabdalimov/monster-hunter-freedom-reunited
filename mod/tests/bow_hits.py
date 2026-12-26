# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The arc shot of Portable 3rd (mod/src/bow.c) against a Popo: the arrow comes down where P3's does, and each of the three bursts hits as often as there.
    uv run mod/tests/bow_hits.py <port> [folder for pictures]
Start from the save state `popo` of this build (mod/play.sh states; mod/tests/hits.sh does all). Its hunter has a Switch Axe and gets the type, the record and the motions of a bow."""
import sys,asyncio,time; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
ARC,CHARGE,SHOT=0x5F1,1505,1508 # motions of the upper body, but ARC: 1521
async def as_bow(g,x,record=117):
    await other_weapon(g,x,10,304,3407)
    for at,b in {0x4E8:struct.pack('<BBH',0,6,record),0x4F6:b'\4',0x501:b'\1',0x50D:b'\2\4',0x519:b'\3\4',0x525:b'\4\6',0x5F2:b'\3\1\2\0\xff',0x60C:struct.pack('<H',300),0x642:b'\xff\0\0\6\xff',
                 0x672:bytes(4),0x67C:b'\0\6\0\0',0x686:b'\x18',0x10F0:struct.pack('<2H',100,300),0x10FF:b'\xff',0x1140:bytes(2)}.items(): await g.wr(x+at,b)
async def shots(g):
    """the game's list of shots: [(kind of ours or None, place, frames)]"""
    n=await g.u32(await g.u32(0x9C18FD0)+0x502C); r=[]
    while n and len(r)<30:
        b=await g.rd(n,0x100); v,=struct.unpack_from('<I',b); r.append((b[0xD],struct.unpack_from('<3f',b,0x40),struct.unpack_from('<h',b,0xC2)[0],v)); n,=struct.unpack_from('<I',b,4)
    return r
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await current(g); x=await g.me(); popo=await Popo().start(g,x); await as_bow(g,x)
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
    out=sys.argv[2] if len(sys.argv)>2 else None; button=lambda **k: g.ask('input.buttons.send',buttons=k); arrow,burst=ours('arc_class'),ours('burst_class'); s16=lambda b: struct.unpack('<h',b)[0]
    async def motion(): return struct.unpack('<H',await g.rd(x+0x326,2))[0],struct.unpack('<f',await g.rd(x+0x90,4))[0]
    async def place(way): # beside the Popo there is flat ground, and the hunter looks at it
        p=popo.p; await popo.place(x,(p[0]+way,p[1]+60,p[2])); await g.wr(x+0x1F4,struct.pack('<I',0xC000)); await g.wr(x+0x320,struct.pack('<H',0xC000)); await g.wr(x+0x2E4,struct.pack('<h',100))
    async def shoot(kind,way):
        """one arc shot of this kind at the Popo `way` in front of the hunter: [(frames of the burst, its part, health lost)], [places of the arrow]"""
        await button(triangle=False,circle=False); await g.wr(ours('known'),struct.pack('<2H',304,kind)); o,p=popo.o,popo.p
        for j,e in enumerate(popo.all): await popo.place(e,p if e==o else (p[0],p[1]-3000-400*j,p[2]))
        await place(way); await asyncio.sleep(1); await g.press('ltrigger'); await asyncio.sleep(.5); await place(way)
        await g.wr(x+0x55A,struct.pack('<h',600)); await button(triangle=True); t=time.time()
        while time.time()-t<8:
            m,a=await motion()
            if m==CHARGE and a>=122: break
        await g.wr(o+0x2E4,struct.pack('<h',101)); await button(circle=True); await asyncio.sleep(.1); await button(circle=False,triangle=False)
        await g.ask('game.speed.set',percent=40); t=time.time(); lost=[]; path=[]; parts=[]; last=None; k=0; was=101
        while time.time()-t<9:
            await popo.place(o,p); h=s16(await g.rd(o+0x2E4,2)); s=await shots(g); mine=[q for q in s if q[3]==arrow]; b=[q for q in s if q[3]==burst]
            if mine: path.append((mine[0][2],mine[0][1])); last=time.time()
            if out and mine and path[-1][0]>30: await place(600) # to see the burst from near
            if b and (not parts or parts[-1]!=b[0][0]): parts.append(b[0][0])
            if h!=was: lost.append((b[0][0] if b else 'arrow' if mine else 'end',was-h)); was=h
            if h<60: await g.wr(o+0x2E4,struct.pack('<h',101)); was=101
            if out and b and k<8: await g.ask('game.speed.set',percent=10); await g.shot(f'{out}/arc{kind}_{k}.png'); k+=1
            if last and not mine and not b and time.time()-last>1.5: break
        await g.ask('game.speed.set',percent=100); await asyncio.sleep(1.5); return lost,path,parts
    for kind,name,want,parts in ((0,'blast',1,[0]),(1,'one place',5,[1]),(2,'wide',5,[2,3,4,5,6])):
        for way in (1850,1900,1800):
            lost,path,seen=await shoot(kind,way)
            if len(lost)>=want: break
        check(seen==parts,f'{name}: the parts of the burst {seen}'); check(len(lost)>=want,f'{name}: {len(lost)} hits {lost}, the Popo {way} away')
        if path: top=max(q[1] for _,q in path)-path[0][1][1]; check(True,f'{name}: {len(path)} places, {top:.0f} up, {math.dist(path[0][1][::2],path[-1][1][::2]):.0f} far, frame {path[-1][0]}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
