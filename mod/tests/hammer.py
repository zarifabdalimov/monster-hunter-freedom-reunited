# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The hammer of Portable 3rd (mod/src/hammer.c) in the training quest: every combo, the three charges standing and running, the way of each
as measured in P3. Four minutes, or in parts:
    uv run mod/tests/hammer.py <port> [1|2|3]     combos, charges, sounds
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
RECORD=56
SET_VOICE=0x0890E1A8 # __sceSasSetVoice
class Log(G):
    """keeps the lines of the log"""
    def __init__(s,ws): super().__init__(ws); s.lines=[]
    async def ask(s,e,**k):
        s.n+=1; t=str(s.n); await s.ws.send(json.dumps({"event":e,"ticket":t,**k}))
        while True:
            r=json.loads(await asyncio.wait_for(s.ws.recv(),10))
            if r.get("event")=="log" and "VOICE" in r.get("message",""): s.lines.append(re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',r["message"])[0])
            if r.get("ticket")==t: return r
def table():
    """{motion 1:xx of P3: [(frame, kind)]}: the list `noises` in the source"""
    t={}
    for m,f,k in re.findall(r'\{ 0x(\w+), (\d+), (\w+),',(ROOT/'mod/src/hammer.c').read_text().split('noises[] =')[1].split('};')[0]): t.setdefault(int(m,16)-0x20,[]).append((int(f),k))
    return t
async def f(g):
    g=Log(g.ws); bad=0; half=sys.argv[2] if len(sys.argv)>2 else '123'
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g)
    check((await g.rd(x+0x1E8,1))[0]==2,'the hunter has a hammer')
    q=await g.pos(); a,=struct.unpack('<H',await g.rd(x+0x1F4,2)); home=(q[0]-500*math.sin(a/65536*math.tau),q[1]+20,q[2]-500*math.cos(a/65536*math.tau)) # room in front for the spin
    old={0x02,0x04,0x06,0x08,0x0C,0x0D}; n=lambda m: m-0x598 if m>=0x598 else m-0x578 # the slots of P3, 1:xx
    async def combo(want,*b,way=None,also=None):
        await g.wr(x+0x55A,struct.pack('<h',300)); await g.wr(x+0x1F4,struct.pack('<I',a)); await g.wr(x+0x320,struct.pack('<H',a))
        got,d,_=await moves(g,x,*b,home=home); got=[n(m) for m in got]; ok=(got==list(want) or got==also) and (way is None or abs(d-way)<25)
        check(ok,f"{' '.join(b)}: {[hex(k) for k in got]}{'' if ok else ', not '+str([hex(k) for k in want])}, {d:.0f} away{'' if way is None else f' (P3 {way})'}")
    await g.press('triangle'); await asyncio.sleep(2.6)
    if '1' in half:
        await combo((2,0xC,2,0xD,0xB),'triangle','triangle@62','-@20','triangle@76',way=24)
        await combo((1,9,2,0xD,0xB),'circle','triangle@46','triangle@62'); await combo((2,),'triangle+circle'); await combo((1,),'circle*8')
        await combo((2,0xC,2,0xD,0xB),'triangle*26',also=[2,0xC,0xD,0xB]); await combo((2,),'triangle','rtrigger@62')
        await combo((1,0xA,5),'circle','rtrigger@56'); await combo((2,0xC,2,0x28,5),'triangle','triangle@62','-@20','rtrigger@76')
        await combo((2,0xC,2,0xD,0xB,0x2C,5),'triangle','triangle@62','-@20','triangle@76','-@36','rtrigger@72')
        await combo((1,),'circle','cross@48')
    if '2' in half:
        await combo((5,),'rtrigger'); await combo((5,0x29,1),'rtrigger','circle@42'); await combo((5,0x22),'rtrigger','triangle@42')
        await combo((5,0x22,0x2A,1),'rtrigger','triangle@42','-@10','circle@44'); await combo((5,0x22,2),'rtrigger','triangle@42','-@10','triangle@44')
        await combo((0x23,),'rtrigger~1.8'); await combo((0x23,0x2B,1),'rtrigger~1.8','circle@56'); await combo((0x23,0x2B,1),'rtrigger~1.8','triangle@56')
        await combo((6,),'rtrigger~3'); await combo((5,),'up+rtrigger~1.5'); await combo((0x23,),'up+rtrigger~2.2')
        await combo((3,4),'up+rtrigger~3.2'); await combo((3,0x24),'up+rtrigger~3.2','triangle@20'); await combo((3,0xB),'up+rtrigger~3.2','-@50','triangle@56')
        await g.press('square'); await asyncio.sleep(3); await combo((0x1E,0x22,2),'up+triangle','triangle@44')
    if '3' in half: # each sound of a new motion starts a voice at its frame, or a tick or two later; the shouts (SWING) come by chance
        r=await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x}'); assert r['event']!='error',r
        heard={}; seen={}; T=table(); await g.ask('game.speed.set',percent=40)
        async def look(m,t):
            seen.setdefault(n(m),[]).append(t)
            if g.lines: heard.setdefault(n(m),[]).extend([t]*len(g.lines)); g.lines.clear()
        async def play(*b): await g.wr(x+0x55A,struct.pack('<h',300)); await moves(g,x,*b,look=look,home=home)
        await play('circle~.2','triangle~.2@46','triangle~.2@62','rtrigger~.3@72'); await play('triangle~.2','triangle~.2@62','rtrigger~.3@76'); await play('circle~.2','rtrigger~.3@56')
        await play('rtrigger~.2','triangle~.2@40','circle~.2@42'); await play('rtrigger~.2','circle~.2@40'); await play('rtrigger~4.8','circle~.2@56'); await play('up+rtrigger~8.2','triangle~.2@16'); await play('up+rtrigger~8.2','-@50','triangle~.2@56'); await play('circle~.2','triangle~.2@46')
        await play('triangle~.2','triangle~.2@62','triangle~.2@76')
        await g.press('square'); await asyncio.sleep(8); await play('up+triangle~.2'); await g.ask('game.speed.set',percent=100); await g.ask('cpu.breakpoint.remove',address=SET_VOICE)
        for m,w in sorted(T.items()):
            h=heard.get(m,[]); z=seen.get(m,[0]); w=[f for f,k in w if k=='SOUND' and min(z)-1<=f<max(z)-6]; lost=[f for f in w if not any(-2<=t-f<=8 for t in h)]
            check(m in heard and not lost,f'sounds of 1:{m:02x}: voices at {sorted({int(t) for t in h})}, table {sorted(set(w))}'+(f', not heard: {lost}' if lost else ''))
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
