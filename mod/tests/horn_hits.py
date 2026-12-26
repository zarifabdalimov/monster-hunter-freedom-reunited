# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The hunting horn of Portable 3rd (mod/src/horn.c) against a Popo: every attack hits, as strong as its power in P3 says.
    uv run mod/tests/horn_hits.py <port> 1|2|3 (parts)    a part takes about a minute; they can run at the same time
Start from the save state `popo`. Its hunter has a Switch Axe and gets the type, the notes and the motions of a horn."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
from horn import OLD
async def f(g):
    bad=0; part=int(sys.argv[2])
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,8,231,3405); await g.wr(x+0x5F5,b'\0')
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    p3=lambda m: OLD.get(m-1400,m-1400-0x20); per={}
    async def hits(name,b,want,way=110):
        """want: {motion 11xx of P3: powers of its blows}"""
        async def follow(m,t): # it stands before the hunter again when a motion begins: some moves go far
            if last[0] and m!=last[0] and p3(m) in want:
                r=await g.rd(x+0x1F4,24); a=struct.unpack_from('<H',r)[0]/65536*math.tau; h=struct.unpack_from('<3f',r,12); popo.p=(h[0]+math.sin(a)*110,popo.p[1],h[2]+math.cos(a)*110)
            last[0]=m
        for more in (0,-40,40,-80,0,20): # the Popo can push the hunter, and its tusks are hard: a fifth of the damage
            if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
            await g.wr(x+0x1102,bytes(9)); await g.wr(x+0x55A,struct.pack('<h',600)); await g.wr(x+0x5F7,bytes(21)); await g.wr(x+0x6A0,bytes(42)); await g.wr(x+0x5F2,b'\4')
            at=popo.p; last=[0]; got,lost=await popo.attack(*b,way=way+more,look=follow); popo.p=at; n={k:[d for j,d in lost if p3(j)==k] for k in want}
            if all(len(n[k])==len(want[k]) and min(n[k])>=.4*min(want[k]) for k in want): break
        check(all(len(n[k])==len(want[k]) for k in want),f"{name}: { {'11%02x'%k:v for k,v in n.items()} }, power { {'11%02x'%k:v for k,v in want.items()} }, motions {' '.join('%x'%p3(m) for m in got)}")
        for k in want:
            for j,(d,w) in enumerate(zip(n[k],want[k])): per[k,j]=max(per.get((k,j),0),d/w) # the best: the first blow turns its tusks to the hunter
    if part==1:
        await hits('triangle',('triangle',),{2:[30]}); await hits('circle',('circle',),{1:[30]}); await hits('select',('select',),{4:[10]}); await hits('both',('triangle+circle',),{7:[45]})
        await hits('smash',('up+triangle',),{6:[33]},170); await hits('pound and its wave',('up+triangle+circle',),{3:[15,45]})
    if part==2:
        await hits('play',('rtrigger',),{0xB:[35]}); await hits('swing and play',('circle','rtrigger@90'),{1:[30],0xB:[35]}); await hits('smash and play',('up+triangle','rtrigger@84'),{6:[33],0xD:[20]},170)
        await hits('back and play',('triangle+circle','rtrigger@76'),{7:[45],0x10:[30]},60); await hits('handle and play',('select','rtrigger@54'),{4:[10],0xF:[25]})
        n=[]
        for _ in range(3): n.append(len((await popo.attack('triangle',way=110))[1]))
        check(n==[1]*3,f'the same swing three times, hits: {n}')
        for w in (110,140,180,220): # a blunt horn on the tusks
            await g.wr(x+0x5F2,b'\0'); got,lost=await popo.attack('circle','-@4','triangle@32',way=w,side=0); got=[m-0x578 for m in got]
            if 0x1D in got: break
        check(got==[1,0x1D,0x1E,1],f"the horn bounces off (1221), goes on with 1130 and 1101: {' '.join('%x'%m for m in got)}")
    if part==3:
        S=('up+triangle','triangle@60','-@80','rtrigger@94','-@110'); L=('triangle+circle','circle@90','triangle@60','-@80','rtrigger@94','-@110')
        await hits('again',(*S,'rtrigger@68'),{0x17:[40],0x10:[30]}); await hits('again, left',(*S,'left+rtrigger@68'),{0x19:[35]}); await hits('again, right',(*S,'right+rtrigger@68'),{0x18:[35]})
        await hits('a long song again',(*L,'rtrigger@68'),{0x14:[33]})
    if per: check(max(per.values())<=1.45*min(per.values()),f'damage for each point of power {min(per.values()):.2f}-{max(per.values()):.2f}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
