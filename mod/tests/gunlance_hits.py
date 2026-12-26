# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The gunlance of Portable 3rd (mod/src/gunlance.c) against a Popo: every new attack hits, how hard, and what it takes from the magazine.
    uv run mod/tests/gunlance_hits.py <port>
Start from the save state `popo`. Its hunter has a Switch Axe and gets the type and the motions of a gunlance."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,9,233,3406); await g.wr(x+0x67D,b'\5')
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    power=await g.rd(x+0x420,2); ammo=lambda: g.rd(x+0x67C,1); S=lambda k: 1401+k-1
    async def attack(*b,kind=0,n=5,way=150,cool=0,times=1):
        """(motions, {motion slot: [damage]}, shells left); kind: 0 normal, 1 long, 2 wide shells"""
        if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
        await g.wr(x+0x67C,bytes([n])); await g.wr(x+0x5F5,bytes([kind])); await g.wr(x+0x672,struct.pack('<h',cool)); await g.wr(x+0x5F2,b'\3'); await g.wr(x+0x10F2,struct.pack('<h',200))
        m,lost=await popo.attack(*b,way=way,quick=(1400+0x1D,)); d={}
        for j,v in lost: d.setdefault(j-1400,[]).append(v)
        return [k-1400 for k in m],d,(await ammo())[0]
    async def tries(ok,*b,**k): # the Popo can push the hunter
        for _ in range(3):
            r=await attack(*b,**k)
            if ok(*r): break
        return r
    say=lambda r: f"{ {hex(k):v for k,v in r[1].items()} }, {r[2]} shells left"
    slam=('circle','circle@40','triangle@50')
    r=await tries(lambda m,d,n: 6 in d,'triangle+circle'); down=max(r[1].get(6,[0])); check(down,f'down slash {say(r)}')
    r=await tries(lambda m,d,n: 0x1C in d,'triangle','triangle@40','-@8','triangle@44',way=200); s=max(r[1].get(0x1C,[0])); check(1.25<s/max(down,1)<1.65,f'slam after two stabs {say(r)}: {s/max(down,1):.2f} of the down slash, 43/30 expected')
    one={}; hard={}
    for kind,name,more in ((0,'normal',1.2),(1,'long',1.45),(2,'wide',1.2)):
        r=await tries(lambda m,d,n: 1 in d,'circle',kind=kind); one[kind]=r[1].get(1,[0]); check(len(one[kind])==1 and one[kind][0] and r[2]==4,f'a {name} shell {say(r)}')
        r=await tries(lambda m,d,n: 1 in d,'triangle','rtrigger+circle~.2@40',kind=kind); v=r[1].get(1,[0])[0]; w=v/max(one[kind][0],1); check(abs(w-more)<.13 and r[2]==4,f'charged {say(r)}: {w:.2f} of a shell, {more} expected')
    await g.wr(x+0x420,struct.pack('<H',struct.unpack('<H',power)[0]*3))
    r=await tries(lambda m,d,n: 1 in d,'circle'); await g.wr(x+0x420,power); check(r[1].get(1)==one[0],f'three times the attack of the weapon: the same shell {say(r)}')
    for kind,part in ((0,1.1),(1,.9),(2,1.0)):
        for n in ((5,3,1) if kind==0 else (3,)):
            r=await tries(lambda m,d,n: 0x1D in d,*slam,'circle@96',kind=kind,n=n,way=200); v=r[1].get(0x1D,[]); w=sum(v)/max(one[kind][0]*n*part,1)
            check(.85<w<1.15 and r[2]==0,f'full burst of {n}, kind {kind} {say(r)}: {sum(v)}, {w:.2f} of {n} shells x {part}')
    r=await tries(lambda m,d,n: 8 in d,*slam,'triangle+circle@84',way=200); check(sum(r[1].get(8,[]))>2*one[0][0] and r[2]==5,f'wyvern fire after the slam {say(r)}')
    c=struct.unpack('<h',await g.rd(x+0x672,2))[0]; check(c>3000,f'it has to cool down, {c} left')
    r=await attack(*slam,'triangle+circle@84',cool=900,way=200); check(8 not in r[1] and 0x24 in r[0],f'not ready: only the click {[hex(k) for k in r[0]]}')
    n=[]
    for _ in range(4): n.append(len((await attack('triangle'))[1].get(5,[]))) # +0x33D of the last hit must not spoil the next
    check(n==[1]*4,f'the same stab four times, hits: {n}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
