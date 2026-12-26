# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""The sounds of the moves of mod/src/sword_shield.c: which numbers of the weapon's bank, or recordings of Portable 3rd (names of more_sounds.h), the game gives to the sound chip in each new move.
Half a minute.     uv run mod/tests/sword_shield_sound.py <port>
Start from the save state `school`. Voices come by chance (n of 8), so only the blade and the shield are asked for."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; import sound
from switch_axe_sound import Log,SET_VOICE
from sword_shield import school
from more_sounds import more_sounds
async def f(g):
    g=Log(g.ws); bad=0; now=asyncio.get_running_loop().time
    assert await patch(g,True); await files(g); m=await school(g); await asyncio.sleep(1)
    head,tab,base=struct.unpack('<3I',await g.rd(await g.u32(0x8A62D84)+0x18+20*2,12)); tab=await g.rd(tab,0x1000); P,S,V=sound.parse(await g.rd(head,0x1000)); ids={}
    for n in range(1,32): # number -> program and note -> recording
        e=tab[16+32*n:][:32]
        for s in P[e[6]][1] if e[0]==1 and e[6] in P else ():
            if s[2]<=e[7]<=s[3]: ids.setdefault(base+V[struct.unpack_from('<H',S[struct.unpack_from('<H',s,12)[0]],10)[0]][0],set()).add(n)
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    for a,name in (await more_sounds(g,4,check)).items(): ids[a]={name[6:]}
    r=await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); assert r['event']!='error',r
    async def do(name,s,want,*b):
        nonlocal bad; ok=False
        for _ in range(3):
            g.lines.clear(); t=now()
            for x in b:
                if isinstance(x,float): await asyncio.sleep(x); continue
                k,_,st=x.partition('/'); k=k.split('+')
                if st: await g.stick(0,1); await asyncio.sleep(.12) # or it is the side slash
                await g.ask('input.buttons.send',buttons={i:True for i in k}); await asyncio.sleep(.06); await g.ask('input.buttons.send',buttons={i:False for i in k})
                if st: await asyncio.sleep(.1); await g.stick(0,0)
            while now()-t<s: await g.rd(m,4); await asyncio.sleep(.04)
            got=[(round(x-t,2),ids.get(int(re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0],16),set())) for x,l in g.lines]; i=0
            for w in want: i=next((j+1 for j in range(i,len(got)) if w in got[j][1]),99)
            ok=i<=len(got)
            if ok: break
        bad+=not ok; print('ok  ' if ok else 'FAIL',f'{name}, numbers {want}:',' '.join(f"{x}s:{'/'.join(map(str,sorted(k,key=str))) or '-'}" for x,k in got),flush=True)
    await do('draw',2.6,(),'triangle')
    await do('slash',1.8,(4,),'triangle'); await do('side slash',1.8,(6,),'circle'); await do('side slash, back slash',2.4,(6,5),'circle',.5,'circle')
    await do('spinning slash',2.6,(6,5),'select'); await do('shield',1.8,('4',),'circle/up'); await do('shield, back of it',2.6,('4','HUNTER_8','61'),'circle/up',.45,'circle'); await do('jump slash',2.4,(6,5,'HUNTER_13'),'triangle+circle'); await do('jump slash, lunge',3,(6,5,5),'triangle+circle',.75,'circle')
    await g.ask('cpu.breakpoint.remove',address=SET_VOICE); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
