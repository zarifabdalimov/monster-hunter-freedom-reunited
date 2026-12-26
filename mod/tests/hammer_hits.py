# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The hammer of Portable 3rd (mod/src/hammer.c) against a Popo: every move hits, with damage in proportion to the powers of P3.
    uv run mod/tests/hammer_hits.py <port> [1|2]     a half each, for two games at the same time
Start from the save state `popo`. Its hunter has a Switch Axe and gets the type and the motions of a hammer."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    bad=0; half=sys.argv[2] if len(sys.argv)>2 else '12'
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,2,30,3399)
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    n=lambda m: m-0x598 if m>=0x598 else m-0x578 # the slots of P3, 1:xx
    PARTS=(.70,.35,.22) # damage for each point of power on the parts of a Popo, about; where a blow lands depends on the place
    fits=lambda d,w: any(abs(d-w*r)<=1+.05*w*r for r in PARTS)
    async def hits(name,b,want,way=110,at=None):
        """want: {motion 1:xx of P3: powers of its blows, in order}: all of them hit, with damage in proportion. at: the hunter comes to its place when this motion starts"""
        for near in (0,30,-30,60,-60,90):
            if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
            await g.wr(x+0x55A,struct.pack('<h',300)); done=[]; p=popo.p
            async def look(m,t):
                if at and not done and m>1400 and n(m)==at:
                    done.append(1); a=struct.unpack('<H',await g.rd(x+0x1F4,2))[0]/65536*math.tau; await popo.place(x,(p[0]-math.sin(a)*(way+near),p[1]+5,p[2]-math.cos(a)*(way+near)))
            got,lost=await popo.attack(*b,way=600 if at else way+near,look=look); hit={k:[d for j,d in lost if n(j)==k] for k in want}
            ok=all(len(hit[k])>=len(v) and all(map(fits,hit[k],v)) for k,v in want.items())
            if ok: break
        check(ok,f"{name}: damage { {hex(k):v for k,v in hit.items()} } for powers { {hex(k):v for k,v in want.items()} }, motions {[hex(n(m)) for m in got]}")
    if '1' in half:
        await hits('circle, triangle, triangle',('circle','-@8','triangle*4@46','-@20','triangle*4@62'),{1:[15],2:[20],0xB:[90]})
        await hits('triangle, three times',('triangle','triangle*4@62','triangle*4@76'),{2:[42],0xC:[20],0xB:[90]})
        m=[]
        for _ in range(3): m.append(len((await popo.attack('circle',way=110))[1])) # a hit must not spoil the next attack
        check(m==[1]*3,f'the same swing three times, hits: {m}')
        await hits('charge 1, circle',('rtrigger','circle*4@42'),{5:[25],1:[15]},150); await hits('charge 1, triangle',('rtrigger','triangle*4@42'),{5:[25]},150)
        await hits('side blow',('rtrigger','triangle*4@42'),{0x22:[20]},260)
        await hits('charge 2',('rtrigger~1.8',),{0x23:[40]},260); await hits('charge 2, swing',('rtrigger~1.8','circle*4@56'),{1:[15]},330)
    if '2' in half:
        await hits('charge 3, with the ground',('rtrigger~3',),{6:[15,76]},110)
        await hits('charge 3 running: the spin, four turns',('up+rtrigger~3.2',),{3:[20,10,10,10],4:[40]},160,3)
        await hits('upswing out of the spin',('up+rtrigger~3.2','triangle*3@20'),{0x24:[60]},110,0x24)
        await hits('the big one out of the spin',('up+rtrigger~3.2','-@50','triangle@56'),{0xB:[90]},110,0xB)
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
