# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The training quest of the Switch Axe to its end, and back to the school (mod/src/school.c). One to two minutes each.
    uv run mod/tests/school_end.py <port> clear|fail|giveup [picture prefix]
Start from the save state `school`. clear: five Giaprey die by blows of the axe (their health is lowered, the hunter set down next to them), then the
page says CLEAR!! and the lesson does not come again. fail: the hunter has 1 health and is hit until the reward is zero, which is the second time. giveup: Abandon Quest in the menu."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; from hunt import travel,hunter
GIAPREY=0x23; QUEST=19; CLEARED,SEEN=504,505
async def f(g):
    what=sys.argv[2]; pre=sys.argv[3] if len(sys.argv)>3 else None; bad=0; now=asyncio.get_running_loop().time; S=asyncio.sleep
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    async def shot(n):
        if pre: await g.shot(f'{pre}{n}.png')
    async def menu(*b,s=.7):
        for k in b: await g.press(k); await S(s)
    async def module():
        r=await g.ask('memory.read',address=0x9A5F220,size=16); return base64.b64decode(r['base64']).split(b'\0')[0].decode('latin1') if 'base64' in r else ''
    async def bit(n): return await g.u32(await g.u32(0x89CC438)+0x4428+n//32*4)>>n%32&1
    async def begin():
        """from the page of the quest into it; how often a lesson had to be closed"""
        await menu('cross','left','cross'); x=0
        for _ in range(60):
            await S(.5)
            if await module()=='game_task.ovl':
                r=await g.ask('memory.read',address=0x9A4F088,size=4); x=struct.unpack('<I',base64.b64decode(r['base64']))[0] if 'base64' in r else 0
                if 0x8800000<x<0xA000000 and any(await g.rd(x+0x200,12)): break
        await S(2.5); gs=await g.u32(0x89CC438); closed=0
        for _ in range(8):
            a=await g.rd(gs+0x1C,4); await S(.3)
            if a!=await g.rd(gs+0x1C,4): break
            if not closed: await shot('lesson')
            closed+=1; await g.press('circle'); await S(.7)
        return x,closed
    async def back():
        """whatever comes until the school is there; saving: no"""
        await g.ask('game.speed.set',percent=300); end=now()+100; k=0
        while now()<end and await module()!='arcade_task.ovl':
            for b in ('circle','right','cross'):
                if await module()!='arcade_task.ovl': await g.press(b); await S(.6) # circle: out of the message of a memory stick that a save state does not have
            k+=1
            if k==3: await shot('result')
        await g.ask('game.speed.set',percent=100); await S(4); return await module()=='arcade_task.ovl'
    assert await patch(g,True); await files(g); old=await g.rd(await g.u32(0x89CC438)+0x4428,64); check(not await bit(CLEARED) and not await bit(SEEN),'the two bits are 0 in an old save')
    await menu('down','cross',*['right']*11); x,closed=await begin(); check(closed==1,'the instructor starts with a lesson'); check(await bit(SEEN)==1,'which is marked as seen')
    if what=='clear':
        kills=0
        for area in (99,94,93,92,97):
            if (await g.rd(x+0x29A,1))[0]!=area: await travel(g,x,area,await g.pos())
            await S(2.5)
            for k in await monsters(g,x):
                if kills>=5 or (await g.rd(k+0x1E8,1))[0]!=GIAPREY: continue
                for _ in range(7):
                    p=struct.unpack('<3f',await g.rd(k+0x200,12)); q=(p[0]+190,p[1]+20,p[2]); h=int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF
                    await g.wr(x+0x2E4,struct.pack('<h',100)); await g.wr(k+0x2E4,struct.pack('<h',1)); await g.wr(k+0x94,bytes(4)) # it holds still
                    await g.wr(x+0x200,struct.pack('<3ff3f',*q,1,*q)); await g.wr(x+0x1F4,struct.pack('<I',h)); await g.wr(x+0x320,struct.pack('<H',h)); await S(.6); await g.press('triangle'); await S(2)
                    if struct.unpack('<h',await g.rd(k+0x2E4,2))[0]<=0: kills+=1; break
                    await g.wr(k+0x94,struct.pack('<f',2))
            if kills>=5: break
        check(kills==5,f'{kills} Giaprey killed'); await g.ask('game.speed.set',percent=400); await S(20); await shot('reward'); await menu('down','down','cross','left','cross')
    elif what=='fail':
        async def health():
            """of the hunter and his area; None while something loads"""
            m=await hunter(g); r=await g.ask('memory.read',address=m+0x29A,size=0x4C) if m else {}; b=base64.b64decode(r.get('base64',''))
            return (b[0],struct.unpack_from('<h',b,0x4A)[0]) if b else None
        faints=0; over=False
        while faints<4 and not over: # the game ends the quest, not this loop
            m=await g.me()
            if (await g.rd(m+0x29A,1))[0]!=99: await travel(g,m,99,await g.pos()); await S(2)
            O=[k for k in await monsters(g,m) if (await g.rd(k+0x1E8,1))[0]==GIAPREY]; await g.ask('game.speed.set',percent=250)
            for n in range(120): # always before the beak of one of them, until it bites
                h=await health()
                if not h or h[1]<=0: break # never write health into one who has fainted: he would faint twice
                if O and n%12==0:
                    k=O[n//12%len(O)]; p=struct.unpack('<3f',await g.rd(k+0x200,12)); a=struct.unpack('<H',await g.rd(k+0x1F4,2))[0]/65536*math.tau; q=(p[0]+150*math.sin(a),p[1]+20,p[2]+150*math.cos(a))
                    await g.wr(m+0x200,struct.pack('<3ff3f',*q,1,*q)); h=await health()
                    if h and h[1]>0: await g.wr(m+0x2E4,struct.pack('<h',1))
                await S(.1)
            else: raise SystemExit('FAIL nobody bites')
            faints+=1; print('      fainted',faints,flush=True); await S(.5); await shot(f'faint{faints}'); up=0
            for _ in range(60): # the camp, healthy again: before that the same faint would count twice
                h=await health(); up=up+1 if h and h[0]!=99 and h[1]>1 else 0
                if up==4: break
                await S(.25)
            else: over=True # he does not come back: the quest has ended
        await g.ask('game.speed.set',percent=100)
        check(faints==3,f'the quest is lost at faint {faints}'); await shot('failed')
    else:
        await menu('start','right',*['down']*4,'cross',s=.9); await shot('abandon'); await menu('left','cross',s=1); await S(3); await shot('gone')
    home=await back(); check(home,'back in the school'); await shot('school')
    if not home: return bad # the rest would look at the same quest, still running
    new=await g.rd(await g.u32(0x89CC438)+0x4428,64); own=bytes([0]*63+[(what=='clear')|2])
    check(await bit(CLEARED)==(what=='clear'),f"finished in the save: {await bit(CLEARED)}"); check(bytes(a|b for a,b in zip(old,own))==new,'no other quest is marked')
    await menu('down','cross',*['right']*11); await shot('page'); x,closed=await begin()
    q=await g.u32(await g.u32(0x89CC438)+0x6AF10)>>16; check(q==20000+QUEST and closed==0,f'quest {q} a second time, without the lesson'); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
