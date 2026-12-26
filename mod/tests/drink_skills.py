# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""MOD_DRINK_WALK with the two skills, and the way the code goes for hunters of other consoles. A minute and a half.
    mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/saves/sword.ppst"     # mod/play.sh saves sword; prints: pid port
    uv run mod/tests/drink_skills.py <port>
Skill 0xAD (faster) and 0xAE (longer) are written into the hunter's list of active skills, 6 bytes at +0x676 (func_088D6A1C). Each case runs with the
original code and with ours: the effect must be the same. For another hunter the number of the own one (+0x28 of D_089CC438) is changed during
the action, so the code takes the hunter for that of another console. This is not a multiplayer game: messages are not tested."""
import sys,asyncio; from drive import *
POTION,FOOD=7,0x2F
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    gs=await g.u32(0x89CC438); x=await g.me(); home=await g.pos(); now=asyncio.get_running_loop().time; heading=await g.rd(x+0x1F4,4)
    async def case(item,skill,walk,other=False,start_with=0):
        await g.stick(0,0); await asyncio.sleep(.5)
        for o in (0x200,0x210): await g.wr(x+o,struct.pack('<3f',*home))
        await g.wr(x+0x1F4,heading); await g.wr(x+0x320,heading[:2]); await g.wr(x+0x2E4,struct.pack('<h',40)); await g.wr(x+0x62E,struct.pack('<h',150)); await g.wr(x+0x55A,struct.pack('<h',100)); # health, most stamina, stamina
        await g.wr(gs+0x6AEA6,struct.pack('<Hh',item,5)); await g.wr(x+0x648,bytes(2)); await g.wr(x+0x676,bytes([skill,0,0,0,0,0])); await asyncio.sleep(.4)
        if start_with: # as when the message of another console comes: the action starts from the outside
            await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.2); await g.wr(gs+0x28,b'\1'); await g.wr(x+0x298,bytes([0,start_with])); await g.wr(x+0x1D5,bytes(3)); await g.ws.send('{"event":"cpu.resume"}')
        else: await g.press('square',5)
        end=now()+9; first=last=None; seen=[]; loops=0; anims=set(); after=0; start=await g.pos(); stop=start; top=0
        while now()<end:
            r=await g.rd(x,0x6A0); act=r[0x299]; frame=await g.u32(gs+0x1C); anim=struct.unpack_from('<H',r,0x326)[0]
            if act in (0x58,0x5A,0x75,0x71):
                if first is None:
                    first=frame; start=struct.unpack_from('<3f',r,0x200)
                    if walk: await g.stick(0,1)
                    if other: await g.wr(gs+0x28,b'\1')
                last=frame; stop=struct.unpack_from('<3f',r,0x200); loops=max(loops,r[0x1D6]) if act in (0x58,0x5A) else loops; anims.add(anim-100 if anim>=100 else anim); top=max(top,struct.unpack_from('<f',r,0xD4)[0])
                if act not in seen: seen.append(act)
            elif first is not None: after=act; break
            await asyncio.sleep(.004)
        await g.wr(gs+0x28,b'\0'); await g.stick(0,0); await asyncio.sleep(.3)
        kept=(await g.rd(x+0x676,1))[0]==skill; hp=struct.unpack('<h',await g.rd(x+0x2E4,2))[0]; left=struct.unpack('<h',await g.rd(gs+0x6AEA8,2))[0]
        return dict(used=first is not None,frames=(last or 0)-(first or 0),moved=round(math.dist(start,stop)),loops=loops,speed=round(top,2),hp=hp,stamina=struct.unpack('<h',await g.rd(x+0x62E,2))[0],left=left,actions=[hex(a) for a in seen],anims=[hex(a) for a in sorted(anims)],after=after,skill=kept)
    R={}; name={POTION:'potion',FOOD:'food'}; skills={0:'no skill',0xAD:'faster',0xAE:'longer'}
    for new in (False,True):
        assert await patch(g,new)
        for item in (POTION,FOOD):
            for skill in skills: R[new,item,skill]=await case(item,skill,True)
    for item in (POTION,FOOD):
        for skill in skills:
            o,n=R[False,item,skill],R[True,item,skill]; text=f"{name[item]}, {skills[skill]}: {n['frames']} frames, {n['moved']} away, {n['loops']} times longer, speed {n['speed']}, health {n['hp']}, most stamina {n['stamina']}; original {o['frames']} frames, {o['loops']} times, health {o['hp']}, stamina {o['stamina']}"
            same=n['used'] and o['used'] and n['left']==o['left']==4 and n['stamina']==o['stamina'] and abs(n['hp']-o['hp'])<=4 and n['loops']==o['loops'] and n['skill']
            check(same and n['moved']>50 and o['moved']==0 and n['after']==0 and n['actions'] in (['0x58'],['0x5a'],['0x58','0x75'],['0x5a','0x71']) and '0x197' not in n['anims'],text)
        n={k:R[True,item,k]['frames'] for k in skills}; o={k:R[False,item,k]['frames'] for k in skills}
        check(n[0xAD]<n[0]-10 and o[0xAD]<o[0]-10,f'{name[item]}: the skill makes it faster'); check(abs((n[0xAE]-n[0])-(o[0xAE]-o[0]))<=3,f'{name[item]}: longer by {n[0xAE]-n[0]} frames, original {o[0xAE]-o[0]}')
    r=await case(FOOD,0xAE,False); check(r['moved']==0 and r['loops']==4 and r['stamina']==R[True,FOOD,0xAE]['stamina'],f"food, longer, without the stick: {r['moved']} away")
    for what,k in (('drinks',dict(item=POTION)),('eats',dict(item=FOOD)),('ends drinking',dict(item=POTION,start_with=0x75)),('ends eating',dict(item=FOOD,start_with=0x71))):
        r=await case(skill=0,walk=True,other=True,**k); check(r['used'] and r['moved']==0 and r['after']==0 and r['left']==5 and r['hp']<45 and r['stamina']==150,f"another hunter {what}: {r['frames']} frames, then stands; does not walk with our stick, no effect of ours (health {r['hp']}, items {r['left']})")
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
