# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The lance of Portable 3rd (mod/src/lance.c) against a Popo: every new move hits with its power, and the counter stance answers a real blow.
    uv run mod/tests/lance_hits.py <port> attacks|charge|guard|counter     a minute each; counter: the Popo's own blow
Start from the save state `popo`. Its hunter has a Switch Axe and gets the type and the motions of a lance."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
N=lambda k:1432+k # motion 1:k of P3
MID,HIGH,POKE=1405,1406,1416
ANSWERS=[N(k) for k in (0x17,0x18,0x1A,0x1B)] # after a blow on the shield, light or strong, without or with the stick
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); x=await g.me(); popo=await Popo().start(g,x); await other_weapon(g,x,3,6,3400)
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    r=lambda on: g.ask('input.buttons.send',buttons={'rtrigger':on})
    async def ready():
        await r(False); await g.stick(0,0); await asyncio.sleep(.3)
        if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(3)
        await g.wr(x+0x55A,struct.pack('<h',600)); await g.wr(x+0x2E4,struct.pack('<h',100))
    part=sys.argv[2] if len(sys.argv)>2 else 'attacks'
    if part=='counter': # the Popos are free and angry; the hunter waits in the stance, turned to the nearest of them
        for _ in range(2): await ready(); await popo.attack('triangle',way=110) # one is hurt
        await ready(); got=[]; now=asyncio.get_running_loop().time; end=now()+75; health=[]
        async def nearest():
            q=await g.pos(); P=[(math.dist(struct.unpack('<3f',await g.rd(k+0x200,12)),q),k) for k in popo.all]; d,k=min(P); p=struct.unpack('<3f',await g.rd(k+0x200,12)); return d,k,p,q
        while now()<end:
            m,=struct.unpack('<H',await g.rd(x+0x324,2))
            if m>1400 and m not in got[-1:]: got.append(m)
            if m in (N(0x16),N(0x15)) or m<1400: # not in the stance
                if any(k in got for k in ANSWERS) and not m>1400: break
                if m<1400:
                    await ready(); d,k,p,q=await nearest()
                    if d>350: await popo.place(x,(p[0]+150,p[1]+20,p[2])); await asyncio.sleep(.5)
                    await r(True); await asyncio.sleep(.1); await g.press('circle'); await asyncio.sleep(.2)
            elif m==N(0x14):
                await g.wr(x+0x414,bytes(2)); d,k,p,q=await nearest(); h=int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF # the stance does not end
                await g.wr(x+0x1F4,struct.pack('<I',h)); await g.wr(x+0x320,struct.pack('<H',h)); health.append(struct.unpack('<h',await g.rd(x+0x2E4,2))[0])
                if d>500: await popo.place(x,(p[0]+150,p[1]+20,p[2]))
            await asyncio.sleep(.02)
        await r(False); k=next((i for i,m in enumerate(got) if m in ANSWERS),None)
        check(k is not None,f'a blow of a Popo in the stance is answered: motions {got[-8:]}, health in the stance {sorted(set(health))}')
        check(k is not None and got[k+1:k+2] in ([HIGH],[MID]),'the thrust follows'); return bad
    power={}
    async def hits(name,b,want,way=110,least=1):
        """every motion of `want` hurts the Popo, `least` times"""
        for _ in range(4): # the Popo can push the hunter
            await ready()
            got,lost=await popo.attack(*b,way=way); n={k:[d for j,d in lost if j==k] for k in want}
            if all(len(v)>=least for v in n.values()): break
        for k,v in n.items():
            if v: power.setdefault((name,k),v[0])
        check(all(len(v)>=least for v in n.values()),f"{name}: { {k:v for k,v in n.items()} }, motions {got}")
    if part!='charge': await hits('triangle, three times',('triangle','triangle@38','-@8','triangle@38'),(MID,))
    if part=='attacks':
      await hits('circle, three times',('circle','circle@38','-@8','circle@38'),(HIGH,))
      await hits('sweep',('triangle+circle',),(N(7),)); await hits('sweep, triangle',('triangle+circle','triangle@64'),(N(7),MID)); await hits('sweep, circle',('triangle+circle','circle@64'),(N(7),HIGH)); return bad
    if part=='charge':
      for _ in range(3): # it runs into the Popo again and again
          await ready(); got,lost=await popo.attack('select','-~1','triangle',way=420); n={k:[v for m,v in lost if m==k] for k in (1402,1412)}
          if all(n.values()): break
      check(all(n.values()),f'charge, thrust at its end: {n}, motions {got}, all {lost}')
      for _ in range(3): # sheathed, running straight at it: the stick follows the camera, so that goes behind the hunter first (or it runs past the Popo)
          await ready(); await g.press('square'); await asyncio.sleep(2.5); got,lost=await popo.attack('ltrigger','-~.5','up+-~.35','up+triangle','-~1.6',way=480); d=[v for m,v in lost if m==1010]
          if d: break
      check(d,f'draw attack: {lost}, motions {got}'); return bad
    async def guarded(name,want,*b,way=110,stick=None): # R is held: it is no button of moves()
        old=popo.place
        for _ in range(5):
            await ready(); n=[]
            await popo.attack(*(('ltrigger','-~.5') if stick else ('-',)),way=way); await r(True); await asyncio.sleep(.75) # up again behind the shield; L: the stick follows the camera
            if stick: await g.stick(*stick); await asyncio.sleep(.1)
            seen=[]; now=asyncio.get_running_loop().time; end=now()+(5 if 'hold' in name else 3.4); todo=list(b)
            while now()<end:
                await old(popo.o,popo.p); q=await g.rd(x+0x90,0x296); m,=struct.unpack_from('<H',q,0x294); t,=struct.unpack_from('<f',q); v,=struct.unpack('<h',await g.rd(popo.o+0x2E4,2))
                if v<101: n.append((m,101-v)); await g.wr(popo.o+0x2E4,struct.pack('<h',101))
                if m>1400 and m not in seen[-1:]: seen.append(m)
                if todo and (todo[0][1] is None or m==todo[0][1] and t>=todo[0][2]):
                    k=todo.pop(0)[0]
                    if k=='release': await r(False)
                    else: await g.ask('input.buttons.send',buttons={k:True}); await asyncio.sleep(.07); await g.ask('input.buttons.send',buttons={k:False})
                await asyncio.sleep(.01)
            await r(False); await g.stick(0,0)
            if any(j==want for j,_ in n): break
        d=[v for j,v in n if j==want]
        if d: power[name,want]=d[0]
        check(d,f'{name}: {n}, motions {seen}')
    await guarded('poke',POKE,('triangle',None))
    await guarded('counter, let go: weak',HIGH,('circle',None),('release',N(0x14),10))
    await guarded('counter, hold: strong',N(0x15),('circle',None),way=130)
    await guarded('run behind the shield, strike',N(0x12),('triangle',None),('triangle',N(0x11),24),way=420,stick=(0,1))
    print('damage:',{f'{a} {b}':v for (a,b),v in power.items()})
    p=lambda k: next((v for (a,b),v in power.items() if b==k),0); s=p(N(0x15)); w=next((v for (a,b),v in power.items() if a.startswith('triangle')),1)
    check(2.0<=s/w<=2.8,f'the strong thrust has 2.4 times the power of a thrust (P3: 2.5): {s} and {w}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
