# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""The sounds of the Switch Axe (mod/src/axe_sound.c), half a minute: is its bank loaded, and which recordings of Portable 3rd
does the game give to the sound chip in each move.     uv run mod/tests/switch_axe_sound.py <port>
Start from the save state `school`. A breakpoint that only writes a line, at __sceSasSetVoice, tells address and time."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; import sound
SET_VOICE=0x0890E1A8
def numbers(head,tab):
    """{recording: numbers of Portable 3rd that play it}"""
    P,S,_=sound.parse(head); r={}
    for i in range(sound.OURS,struct.unpack_from('<I',tab,12)[0]):
        e=tab[16+32*i:][:32]
        for s in P[e[6]][1] if e[0]==1 and e[6] in P else ():
            if s[2]<=e[7]<=s[3]: r.setdefault(struct.unpack_from('<H',S[struct.unpack_from('<H',s,12)[0]],10)[0],set()).add(i-sound.OURS)
    return r
class Log(G):
    """keeps the lines of the log"""
    def __init__(s,ws): super().__init__(ws); s.lines=[]
    async def ask(s,e,**k):
        s.n+=1; t=str(s.n); await s.ws.send(json.dumps({"event":e,"ticket":t,**k}))
        while True:
            r=json.loads(await asyncio.wait_for(s.ws.recv(),10))
            if r.get("event")=="log" and "VOICE" in r.get("message",""): s.lines.append((asyncio.get_running_loop().time(),r["message"]))
            if r.get("ticket")==t: return r
async def f(g):
    g=Log(g.ws); bad=0; now=asyncio.get_running_loop().time
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    assert await patch(g,True); await files(g); model=await lend(g)
    for b in ('cross','cross','left','cross'): await g.press(b); await asyncio.sleep(1.1)
    await asyncio.sleep(10); await g.press('circle'); await asyncio.sleep(1.5); m=await g.me()
    new=ROOT/'build/new_files'; head,own,tab,raw=[(new/n).read_bytes() for n in (f'more/{26+model}.bin',f'more/{52+model}.bin','6658.bin','axe_sound.raw')]; V=sound.parse(head)[2]; ids=numbers(head,tab)
    code=ours('axe_recordings')
    p=await g.u32(0x8A62D84); a,_,base=struct.unpack('<3I',await g.rd(p+0x18+20*2,12)); hd=await g.rd(a,0x1000)
    L=sound.parse(hd)[2] if hd[:4]==b'Head' else []; place=[(v[0]+base)&0xFFFFFFFF for v in L]; ok=len(L)>len(V)
    for v,a in zip(V,place): ok&=await g.rd(a,64)==(raw[v[0]-sound.OWN:] if v[0]&sound.OWN else own[v[0]:])[:64]
    check(ok,f'the bank: {len(L)} recordings, {len(V)} of the axe, {sum(a>=code for a in place)} of them in our code')
    r=await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); assert r['event']!='error',r
    async def tap(*b): await g.ask('input.buttons.send',buttons={k:True for k in b}); await asyncio.sleep(.06); await g.ask('input.buttons.send',buttons={k:False for k in b})
    async def do(name,s,want,*b,mash=False):
        """the numbers of Portable 3rd that must be heard, in this order; a recording may belong to more than one"""
        await g.wr(m+0x1140,struct.pack('<h',100)); g.lines.clear(); t=now(); await tap(*b)
        while now()-t<s: await (tap('triangle') if mash and now()-t<4.2 else g.rd(m,4)); await asyncio.sleep(.04)
        got=[]
        for x,l in g.lines:
            n=int(re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0],16); k=next((i for i,a in enumerate(place[:len(V)]) if a==n),None)
            if k is not None: got.append((round(x-t,2),sorted(ids[k])))
        i=0
        for w in want: i=next((j+1 for j in range(i,len(got)) if w in got[j][1]),99)
        check(i<=len(got),f'{name}: {" ".join(f"{x}s:{"/".join(map(str,k))}" for x,k in got)}'+('' if got else str(g.lines[:3])))
    await do('draw',2.6,(2,9,3,5),'triangle'); await do('chop',4,(9,2),'triangle'); await do('to sword mode',3.2,(64,1,2,3),'rtrigger'); await do('cut',3.6,(2,8,2),'triangle')
    await do('discharge',9.5,(64,1,70,4,7,71,61,8,62,4,3,5),'triangle','circle',mash=True); await do('sheathe',2.5,(64,3,1,2,6),'square')
    await g.ask('cpu.breakpoint.remove',address=SET_VOICE); return bad
if __name__=="__main__": sys.exit(asyncio.run(run(f,sys.argv[1])))
