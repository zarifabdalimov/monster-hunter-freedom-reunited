# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""The sounds of the hunting horn of Portable 3rd (mod/src/horn.c): at each frame where P3 plays a sound in a new motion, does the game give a
recording to the sound chip?     uv run mod/tests/horn_sound.py <port>      a minute, from the save state `school`"""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
from switch_axe_sound import Log,SET_VOICE
from horn import RECORD,OLD
SEQ=(('up+triangle','triangle@60'),('triangle+circle','rtrigger@76'),('up+triangle+circle','rtrigger@132'),('select','rtrigger@54'),('triangle',),('circle',),('up+triangle+circle','circle@90'),('up+triangle+circle','select@90'),
     ('up+triangle+circle','up+triangle@90'),('triangle','triangle@70','-@10','rtrigger@80','-@110','rtrigger@68'),('triangle+circle','circle@90','triangle@60','-@80','rtrigger@94','-@110','left+rtrigger@68'))
async def f(g):
    g=Log(g.ws); bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g); home=await g.pos()
    noises={} # {slot: frames of its sounds}, from our own code; steps and slides may be silent on some grounds
    for s,t,k,i in re.findall(r'\{ (\w+), (\d+), (\w+), (\w+) \}',(ROOT/'mod/src/horn.c').read_text().split('noises[] = {')[1].split('};')[0]):
        if k in ('SOUND',): noises.setdefault(int(s,0),set()).add(int(t))
    r=await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); assert r['event']!='error',r
    heard={}; most={}; first={}; n=0
    async def look(m,t):
        nonlocal n
        if m>1400: first[m-1400]=min(first.get(m-1400,999),t); most[m-1400]=max(most.get(m-1400,0),t)
        for _,l in g.lines[n:]: heard.setdefault(m-1400,[]).append((t,re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0]))
        n=len(g.lines)
    await g.press('triangle'); await asyncio.sleep(3)
    for b in SEQ: await g.wr(x+0x55A,struct.pack('<h',600)); got,_,_=await moves(g,x,*b,home=home,look=look); print('    ',' '.join(b),'|',' '.join('%x'%OLD.get(m-1400,m-1400-0x20) for m in got),flush=True)
    await g.ask('cpu.breakpoint.remove',address=SET_VOICE); seen=0
    for s in sorted(noises):
        if s not in most: continue
        seen+=1 # some begin in the middle
        want=sorted(t for t in noises[s] if first[s]<=t+4 and t<most[s]-4); h=heard.get(s,[]); no=[t for t in want if not any(-3<=u-t<=10 for u,_ in h)]
        check(not no,f"11{OLD.get(s,s-0x20):02x}: sounds at {want}, heard at {sorted({int(u) for u,_ in h})}, {len({a for _,a in h})} recordings"+(f', not {no}' if no else ''))
    check(seen>=16,f'{seen} motions'); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
