# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The sounds of the new moves of the bowguns (mod/src/bowgun.c): which recordings start at which frame of the motion. Half a minute.
    uv run mod/tests/bowgun_sound.py <port> light|heavy
Start from the save build/saves/lightbow.ppst or heavybow.ppst of this build. A breakpoint at __sceSasSetVoice only writes a line."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; from switch_axe_sound import Log,SET_VOICE
from bowgun import load,ROLL,RIGHT,LEFT,BACK,SMALL,CROUCH,FIRE,RISE
async def f(g):
    g=Log(g.ws); bad=0; light=sys.argv[2]=='light'; now=asyncio.get_running_loop().time
    await patch(g,True); x=await g.me(); home=await g.pos(); b=lambda **k: g.ask('input.buttons.send',buttons=k)
    if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(2.5)
    await load(g,x)
    async def st(): r=await g.rd(x+0x90,0x298); return struct.unpack_from('<H',r,0x294)[0],struct.unpack_from('<f',r)[0]
    # frames of P3 at which something must start: voice, cloth, steps
    moves=[('roll',ROLL,0,False,(4,20,28,46)),('side +',RIGHT,90,True,(4,20,26) if light else (2,22,40)),('side -',LEFT,-90,True,(4,20,26) if light else (4,22,62))]
    if light: moves.append(('back',BACK,None,False,(4,20,24)))
    for name,motion,way,shot,frames in moves:
        await g.stick(0,0); await asyncio.sleep(2); await g.wr(x+0x200,struct.pack('<3f',*home)); await g.wr(x+0x55A,struct.pack('<h',600)); await g.press('ltrigger'); await asyncio.sleep(1)
        if shot: await g.press('circle'); await asyncio.sleep(.7)
        await g.ask('game.speed.set',percent=40); await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); g.lines.clear(); r=[]; k=0; t=now()
        if way is not None: a=math.radians(way); await g.stick(-math.sin(a),math.cos(a))
        await b(cross=True)
        while now()-t<4.5:
            m,a=await st()
            if m==motion: await b(cross=False)
            for _,l in g.lines[k:]:
                if m==motion: r.append((round(a),re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0]))
            k=len(g.lines)
        await b(cross=False); await g.stick(0,0); await g.ask('cpu.breakpoint.remove',address=SET_VOICE); await g.ask('game.speed.set',percent=100)
        miss=[q for q in frames if not any(q-2<=a<=q+6 for a,_ in r)]; bad+=bool(miss); print('FAIL' if miss else 'ok  ',name,r,'nothing at' if miss else '',miss or '',flush=True)
    if not light: # the crouch: gun, cloth, steps at the frames of P3 (0x9E4A1A8, 0x9E4A2FC, 0x9E494E0); the shot itself is the game's
        await g.stick(0,0); await asyncio.sleep(2); await g.ask('game.speed.set',percent=40); await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); g.lines.clear(); k=0; r={}
        async def listen(s):
            nonlocal k; t=now()
            while now()-t<s:
                m,a=await st()
                for _,l in g.lines[k:]: r.setdefault(m,[]).append((round(a),re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0]))
                k=len(g.lines)
        for keys,s in ((('triangle','circle'),8),(('circle',),1.5),(('circle',),3),(('cross',),4.5)): await b(**{q:True for q in keys}); await asyncio.sleep(.15); await b(**{q:False for q in keys}); await listen(s)
        await g.ask('cpu.breakpoint.remove',address=SET_VOICE); await g.ask('game.speed.set',percent=100)
        for name,motion,frames in (('crouch',CROUCH,(6,22,26,70,82,96,118)),('shot',FIRE,(4,24)),('rise',RISE,(18,32,40,62))):
            got=r.get(motion,[]); miss=[q for q in frames if not any(q-2<=a<=q+6 for a,_ in got)]; bad+=bool(miss); print('FAIL' if miss else 'ok  ',name,got,'nothing at' if miss else '',miss or '',flush=True)
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
