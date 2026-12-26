# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The bowguns against a Popo (mod/src/bowgun.c): the blow hits, the quick shot after it hits as the plain one does, the crouched fire hits with every round.
    uv run mod/tests/bowgun_hits.py <port> [light|heavy]
Start from the save state `popo` of this build (mod/play.sh states; mod/tests/hits.sh does all). Its hunter has a Switch Axe and gets the type, the record and the motions of a gun."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
from bowgun import load,BLOW,RAISE,SMALL
async def as_gun(g,x,light):
    await other_weapon(g,x,5 if light else 1,0x5A if light else 0x65,3402 if light else 3398)
    part=lambda n: bytes([n,4])+bytes(10)
    for at,b in {0x4E8:struct.pack('<BBH',0,6,2 if light else 0x46)+bytes(10),0x4F6:b'\4'+bytes(9),0x500:part(0)[:0]+b'\0\1'+bytes(10),0x50C:b'\0'+part(2)[:11],0x518:b'\0'+part(3)[:11],0x524:b'\0\4\6'+bytes(9),0x5F2:b'\2\0\xff\0',
                 0x60C:struct.pack('<H',300 if light else 150),0x640:bytes.fromhex('00003c0006063c00')+bytes(8),0x672:bytes(4),0x678:bytes.fromhex('0000000006060000')+bytes(4),0x686:bytes(2)}.items(): await g.wr(x+at,b)
async def f(g):
    bad=0; light=(sys.argv[2:] or ['light'])[0]=='light'
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await current(g); x=await g.me(); popo=await Popo().start(g,x); await as_gun(g,x,light)
    await g.press('circle'); await asyncio.sleep(1) # the state has a menu open
    await load(g,x)
    if not light: at=0x8960B9C+0x46*28+0x18; await g.wr(at,struct.pack('<I',await g.u32(at)&~6)) # this gun shoots crouched with the highest Normal it loads: make that Lv1, which is in it
    clip=(await g.rd(x+0x67C,1))[0]; check(clip>0,f'loaded: {clip}')
    async def attack(*steps,way,limit=5):
        """steps: (button, motion, frame): the button at this frame of the motion. [(motion, health lost)]"""
        p=popo.p; o=popo.o; a=struct.unpack('<H',popo.a[:2])[0]/65536*math.tau+math.pi/2; q=(p[0]+math.sin(a)*way,p[1]+20,p[2]+math.cos(a)*way); h=int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF
        for j,e in enumerate(popo.all): await popo.place(e,p if e==o else (p[0]+2500+400*j,p[1],p[2]))
        await popo.still(); await popo.place(x,q); await g.wr(x+0x1F4,struct.pack('<I',h)); await g.wr(x+0x320,struct.pack('<H',h)); await g.wr(x+0x2E4,struct.pack('<h',100)); await g.wr(o+0x2E4,struct.pack('<h',101)); await g.press('ltrigger'); await asyncio.sleep(1)
        async def press(keys): keys=keys.split('+'); await g.ask('input.buttons.send',buttons={k:True for k in keys}); await asyncio.sleep(.1); await g.ask('input.buttons.send',buttons={k:False for k in keys})
        lost=[]; acts=[]; steps=list(steps); t=asyncio.get_event_loop().time(); seen=[]
        while asyncio.get_event_loop().time()-t<limit:
            r=await g.rd(x+0x90,0x298); m=struct.unpack_from('<H',r,0x294)[0]; fr=struct.unpack_from('<f',r)[0]
            if not seen or seen[-1]!=m: seen.append(m)
            c=(await g.rd(x+0x298,2)).hex()
            if not acts or acts[-1]!=c: acts.append(c)
            if steps and (steps[0][1] is None or m==steps[0][1] and fr>=steps[0][2]): await press(steps.pop(0)[0])
            await popo.still(); v,=struct.unpack('<h',await g.rd(o+0x2E4,2))
            if v<101: lost.append((m,101-v)); await g.wr(o+0x2E4,struct.pack('<h',101))
        return seen,lost,acts
    shot,rounds=('0108',5) if light else ('0100',1) # this light gun fires this ammunition rapidly: five rounds for one press
    seen,plain,acts=await attack(('circle',None,0),way=700); check(len(plain)==rounds and shot in acts,f'the plain shot: {acts} {plain}')
    seen,blow,_=await attack(('select',None,0),way=170); check(len(blow)==1 and blow[0][0]==BLOW,f'the blow: {seen} {blow}')
    seen,both,acts=await attack(('select',None,0),('circle',BLOW,48),way=170); check(len(both)==1+rounds and both[0][0]==BLOW and RAISE in seen and shot in acts,f'the blow and the quick shot: {acts} {both}')
    seen,quick,acts=await attack(('select',None,0),('circle',BLOW,48),way=700); check(quick==plain and shot in acts,f'the quick shot from where the plain one stood, the same rounds: {quick}')
    if not light:
        seen,hit,acts=await attack(('triangle+circle',None,0),*[('circle',1438,0)]*6,way=700,limit=8); used=30-struct.unpack('<h',await g.rd(x+0x7C6,2))[0]
        check(len(hit)==used>=2 and all(v==plain[0][1] for _,v in hit),f'crouched: {used} rounds, each hits as hard as the plain shot: {acts} {hit}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
