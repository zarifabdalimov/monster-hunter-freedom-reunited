# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The sounds of the arc shot (mod/src/bow.c): the string and the arrow at P3's frames, the step, the fall and the burst. Half a minute.
    uv run mod/tests/bow_sound.py <port>
Start from the save build/saves/bow.ppst of this build (mod/play.sh saves bow). A breakpoint at __sceSasSetVoice only writes a line."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; from switch_axe_sound import Log,SET_VOICE
async def f(g):
    g=Log(g.ws); bad=0; now=asyncio.get_running_loop().time
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    await patch(g,True); x=await g.me(); b=lambda **k: g.ask('input.buttons.send',buttons=k); home=await g.pos()
    async def st(): r=await g.rd(x+0x90,0x298); return struct.unpack_from('<H',r,0x296)[0],struct.unpack_from('<f',r)[0]
    async def shot(circle,kind=0):
        """[(motion, frame, recording)] of a charge to the third level and its shot"""
        await b(triangle=False,circle=False); await asyncio.sleep(2.5); await g.wr(x+0x200,struct.pack('<3f',*home)); await g.wr(ours('known'),struct.pack('<2H',304,kind)); await g.wr(x+0x55A,struct.pack('<h',600))
        await b(triangle=True); t=now()
        while now()-t<8 and not (((s:=await st())[0]==1505) and s[1]>=122): pass
        await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); g.lines.clear(); r=[]; k=0; t=now()
        await b(**({'circle':True} if circle else {'triangle':False}))
        while now()-t<3:
            s=await st(); 
            if now()-t>.3: await b(triangle=False,circle=False)
            for _,l in g.lines[k:]: r.append((s[0],round(s[1]),round(now()-t,2),re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0]))
            k=len(g.lines)
        await g.ask('cpu.breakpoint.remove',address=SET_VOICE); return r
    old=await shot(False); fired={v for m,a,t,v in old if m==1508 and a<20}; print('a shot:',old)
    for kind,name in enumerate(('blast','one place','wide')):
        new=await shot(True,kind); arc=[(a,v) for m,a,t,v in new if m==1521 and t<.8]; print(name,new)
        check(any(8<=a<=14 for a,_ in arc),f'{name}: the string at frame 10'); check(any(12<=a<=20 and v in fired for a,v in arc),f'{name}: the arrow at frame 14, the same as in a shot')
        burst={v for m,a,t,v in new if 1.5<t}-{v for _,v in arc}; check(len(burst)>=1,f'{name}: the burst {burst}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
