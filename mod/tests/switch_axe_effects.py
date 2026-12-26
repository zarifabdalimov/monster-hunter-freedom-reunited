# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The effects of the Switch Axe (mod/src/effects.c, axe_effects.c): when they start and end, many at once, another area.
    uv run mod/tests/switch_axe_effects.py <port> moves [folder for pictures]     state `school`, a minute
    uv run mod/tests/switch_axe_effects.py <port> area [folder for pictures]      state `axe_quest` (mod/play.sh states), half a minute
The look is compared with Portable 3rd by eye, picture by picture: see CLAUDE.md, "Effects"."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
EFFECT,EFFECTS,PARTICLE,PARTICLES=240,24,352,160 # sizes of the structures in effects.c
async def f(g):
    part=sys.argv[2]; pictures=sys.argv[3] if len(sys.argv)>3 else None; bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    E,P=ours('effects'),ours('particles'); data=ours('effect_data')
    async def running(all=True):
        """[(number of the effect in the set, bone, held)] and how many particles; all=False: not these, much memory in a loop delays the buttons"""
        b=await g.rd(E,EFFECT*EFFECTS); out=[]
        for k in range(EFFECTS):
            e=b[k*EFFECT:][:EFFECT]
            if e[0]: out.append((numbers[struct.unpack_from('<I',e,20)[0]],e[1],e[3]))
        if not all: return out,0
        q=await g.rd(P,PARTICLE*PARTICLES); return out,sum(1 for k in range(PARTICLES) if struct.unpack_from('<I',q,k*PARTICLE+16)[0])
    async def know():
        """{address of the emitters: number of the effect}"""
        s=data+await g.u32(data); n=await g.u32(s); at=struct.unpack(f'<{n}I',await g.rd(s+8,4*n)); return {s+a+await g.u32(s+a+4)+8:k for k,a in enumerate(at)}
    async def shot(n):
        if pictures: await g.shot(f'{pictures}/{n}.png')
    async def many(x,number,bone,how,count):
        """starts an effect many times (what glows has no end then), as effect_start() would"""
        s=data+await g.u32(data); a=s+await g.u32(s+8+4*number); n,em=struct.unpack('<2I',await g.rd(a,8)); c=await g.u32(a+em+4); kinds=[a+o for o in struct.unpack(f'<{c}I',await g.rd(a+8,4*c))]
        e=struct.pack('<4b3h2BI2I',1,bone,how,0,0,0,5,0,(await g.rd(x+0x29A,1))[0],0,x,a+em+8)+struct.pack('<16I',*kinds,*[0]*(16-c))+struct.pack('<i7f',c,1,0,0,0,0,40,60)+bytes(32)+b'\xff'*16
        e+=bytes(EFFECT-64-len(e))+struct.pack('<16f',1,0,0,0,0,1,0,0,0,0,1,0,*await g.pos(),1)
        await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.2)
        for k in range(count): await g.wr(E+EFFECT*(EFFECTS-1-k),e)
        await g.ws.send('{"event":"cpu.resume"}')
    async def speed(x,ticks=40):
        """the longest of some ticks of the game, in ms of the PSP: 33.4 is 30 pictures a second; and the most particles"""
        at=x+0x90; await g.ask('memory.breakpoint.add',address=at,size=4,enabled=True,log=False,read=False,write=True,change=False); t=[]; n=0
        for k in range(ticks):
            if k%3==0: n=max(n,(await running())[1])
            await g.ws.send('{"event":"cpu.resume"}')
            while True:
                r=json.loads(await asyncio.wait_for(g.ws.recv(),10))
                if r.get('event')=='cpu.stepping': t.append(r['ticks']); break
        await g.ask('memory.breakpoint.remove',address=at,size=4); await g.ws.send('{"event":"cpu.resume"}'); return max(b-a for a,b in zip(t,t[1:]))/222e3,n
    if part=='moves':
        assert await patch(g,True); await files(g); await lend(g); numbers=await know(); x=await school(g)
        async def full(): await g.wr(x+0x1140,struct.pack('<h',100))
        seen={}
        async def look(m,t):
            r,_=await running(False)
            for e in r: seen.setdefault(m-1400,set()).add(e)
        async def do(*b): seen.clear(); await full(); r=await moves(g,x,*b,look=look); print('    ',*b[:3],r[0]); await asyncio.sleep(.8); return dict(seen)
        await do('triangle'); r,n=await running(); check(not r and not n,'axe in the hand: no effect')
        s=await do('rtrigger'); check((0xC,14,0) in s.get(0x28,()),f'to the sword: sparks {s}')
        await asyncio.sleep(1); r,n=await running(); check(not r and not n,'standing with the sword: no glow, as in P3')
        s=await do('triangle'); check({(7,14,0),(8,14,0)}<=s.get(0x14,set()),f'a cut glows {s}')
        s=await do('triangle+circle','triangle@82','triangle*30'); check({(0,18,0),(1,18,0),(7,18,1),(8,18,1)}<=s.get(0x16,set()),'stab: burst, smoke, glow that stays')
        check({(7,18,1),(8,18,1)}<=s.get(0x17,set()),'the glow stays through the shaking'); check((2,1,0) in s.get(0x19,()) and (0xC,14,0) in s.get(0x19,()),f'blast, then sparks {s.get(0x19)}')
        await asyncio.sleep(1.5); r,n=await running(); check(not r and not n,f'all of it is over {r} {n}')
        await do('rtrigger') if not (await g.rd(x+0x7C5,1))[0] else None
        await full(); await g.press('triangle',4); await asyncio.sleep(.1); await do('triangle+circle'); await asyncio.sleep(1.5); r,n=await running(); check(not r and not n,'a discharge that stops early leaves no glow')
        quiet,_=await speed(x); await many(x,2,1,1,20); slow,n=await speed(x); await many(x,2,1,1,20); await asyncio.sleep(.2); await shot('many')
        check(n>60 and slow<quiet+1,f'{n} particles of 20 blasts: the longest tick {slow:.2f} ms, without them {quiet:.2f}')
        await g.wr(E,bytes(EFFECT*EFFECTS)); await g.wr(P,bytes(PARTICLE*PARTICLES))
    else:
        assert await current(g); numbers=await know(); x=await g.me()
        async def area(): return struct.unpack('<H',await g.rd(x+0x29A,2))[0]
        fn=await g.u32(await g.u32(await g.u32(await g.u32(0x9A4F060)))+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12)) # as in goto_ore.py
        module=((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]; ex=await g.u32(module+0x30)
        lead,ex_x,ex_y,ex_z,rad,height=struct.unpack('<I5f',await g.rd(ex,24)); here=await area()
        await many(x,8,18,0,8); await asyncio.sleep(1); r,n=await running(); await shot('before'); check(len(r)==8 and n>10,f'{len(r)} effects that do not end, {n} particles, area {here}')
        await many(x,8,18,0,8)
        for _ in range(25):
            if await area()!=here: break
            for a in (0x200,0x210): await g.wr(x+a,struct.pack('<3f',ex_x,ex_y+min(height,1000),ex_z))
            await asyncio.sleep(.8)
        to=await area(); check(to!=here,f'another area: {to}'); await asyncio.sleep(6); r,n=await running(); await shot('after'); check(not r and not n,f'no effect came along {r} {n}')
        a=await g.rd(x+0x90,4); await asyncio.sleep(.3); check(a!=await g.rd(x+0x90,4),'the game runs')
    if part=='area': # the same when the quest ends, by the menu; its module and the hunter go away
        await many(x,8,18,0,8); await asyncio.sleep(.5); r,_=await running(); check(len(r)==8,'effects again')
        for b in ('start','right','up','up','cross','left','cross'): await g.press(b); await asyncio.sleep(.9); await shot('leave_'+b)
        for _ in range(20):
            await asyncio.sleep(1.5); await g.press('cross'); r,n=await running(); name=(await g.rd(0x9A5F220,16)).split(b'\0')[0]
            if name!=b'game_task.ovl': break
        await asyncio.sleep(8); await shot('left'); c=await g.u32(await g.u32(0x89CC438)+0x1C); await asyncio.sleep(.5)
        check(name!=b'game_task.ovl' and not r and not n and c!=await g.u32(await g.u32(0x89CC438)+0x1C),f'out of the quest, the game runs, no effect {name} {r}')
    print('FAILED' if bad else 'all good'); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
