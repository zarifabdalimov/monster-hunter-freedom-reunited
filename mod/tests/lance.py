# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The lance of Portable 3rd (mod/src/lance.c) in the training quest: which motion follows which, as measured in Portable 3rd with the same buttons.
    uv run mod/tests/lance.py <port> combos|guard|sounds     a minute each
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py.
A blow on the shield is made by writing it into the hunter, as a monster would (a real one: lance_hits.py counter)."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; from more_sounds import more_sounds
RECORD=103
N=lambda k:1432+k # motion 1:k of P3
MID,HIGH,POKE,CHARGE,RUN,STOP,END=1405,1406,1416,1401,1402,1403,1412
UP,POSE,DOWN,LEFT,RIGHT,BACK,HIT,PUSHED=1005,1006,1007,1014,1015,1016,1413,1415
NAMES={MID:'thrust',HIGH:'high',POKE:'poke',CHARGE:'charge',RUN:'run',STOP:'stop',END:'end of charge',UP:'shield up',POSE:'guard',DOWN:'shield down',LEFT:'left',RIGHT:'right',BACK:'back',HIT:'guarded',PUSHED:'pushed',
    N(7):'sweep',N(8):'sweep>thrust',N(9):'sweep>high',N(0xD):'strike>thrust',N(0x11):'advance',N(0x12):'strike',N(0x14):'counter stance',N(0x15):'strong counter',N(0x16):'weak counter',
    N(0x17):'counter',N(0x18):'strong blow>thrust',N(0x19):'thrown back',N(0x1A):'counter thrust',N(0x1B):'strong blow>high'}
WAY={'up':(0,1),'down':(0,-1),'left':(-1,0),'right':(1,0)}; KEY={'tri':'triangle','cir':'circle','r':'rtrigger','sel':'select','cross':'cross','sq':'square'}
class Log(G):
    """keeps the lines of the log"""
    def __init__(s,ws): super().__init__(ws); s.lines=[]
    async def ask(s,e,**k):
        s.n+=1; t=str(s.n); await s.ws.send(json.dumps({"event":e,"ticket":t,**k}))
        while True:
            r=json.loads(await asyncio.wait_for(s.ws.recv(),10))
            if r.get("event")=="log" and "VOICE" in r.get("message",""): s.lines.append(r["message"])
            if r.get("ticket")==t: return r
async def f(g):
    g=Log(g.ws); bad=0; now=asyncio.get_running_loop().time; part=sys.argv[2] if len(sys.argv)>2 else 'combos'
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g); home=await g.pos()
    check((await g.rd(x+0x1E8,1))[0]==3,'the hunter has a lance'); heard={}; ours=await more_sounds(g,3,check)
    async def play(text):
        """words: a button or several (tri+cir), @f: at frame f of the motion, @m/f: of motion m; +r, -r: hold, let go, also the stick; =s: wait; !n: a blow of strength n from the front"""
        await g.stick(0,0); await g.wr(x+0x200,struct.pack('<3f',*home)); await asyncio.sleep(.25); await g.press('ltrigger'); await asyncio.sleep(.6)
        for o in (0x62E,0x55A): await g.wr(x+o,struct.pack('<h',300))
        await g.wr(x+0x2E4,struct.pack('<h',100)); L=[]; g.lines.clear()
        async def see():
            r=await g.rd(x+0x90,0x296); m,=struct.unpack_from('<H',r,0x294); t,=struct.unpack_from('<f',r)
            if m>1001 and (not L or L[-1][0]!=m or L[-1][2]>t): L.append([m,t,t])
            elif m==1001: L.append([m,t,t]) if L and L[-1][0]!=m else None
            if L: L[-1][2]=t
            for l in g.lines: heard.setdefault(m,set()).add(int(re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0],16))
            g.lines.clear(); await asyncio.sleep(.004); return m,t
        async def wait(s):
            t=now()+s
            while now()<t: await see()
        async def keys(ks,on): await g.ask('input.buttons.send',buttons={KEY[k]:on for k in ks})
        for w in text.split():
            w,_,at=w.partition('@'); end=now()+4
            if at:
                m0,_,a=at.rpartition('/')
                while now()<end:
                    m,t=await see()
                    if (not m0 or m==int(m0)) and int(a)<=t<int(a)+14: break
            if w[0]=='=': await wait(float(w[1:])); continue
            if w[0]=='!':
                await g.ws.send('{"event":"cpu.stepping"}'); a,=struct.unpack('<H',await g.rd(x+0x1F4,2))
                for o,d in ((0x3CA,b'\1\0'),(0x3B8,struct.pack('<h',4)),(0x3CC,bytes([int(w[1:])])),(0x360,struct.pack('<H',a+0x8000&0xFFFF)),(0x285,b'\1')): await g.wr(x+o,d)
                await g.ws.send('{"event":"cpu.resume"}'); await wait(.05); continue
            hold=w[0] in '+-'; ks=w[1:] if hold else w; ks=ks.split('+'); st=[k for k in ks if k in WAY]; bs=[k for k in ks if k not in WAY]
            if st: await g.stick(*(WAY[st[0]] if w[0]!='-' else (0,0))); await wait(.06)
            if bs: await keys(bs,w[0]!='-')
            if not hold:
                await wait(.08); await keys(bs,False)
                if st: await g.stick(0,0)
            await wait(.03)
        end=now()+7
        while now()<end:
            m,t=await see()
            if m in (1,1001): break
        return [q for q in L if q[0]!=1001]
    async def want(text,*w):
        for _ in range(2): # a blow can come in the short time when the game writes there itself
            L=await play(text); got=[]
            for m,a,b in L:
                if m not in got[-1:] or m in (MID,HIGH,BACK) and a<=14: got.append(m)
            if got==list(w): break
        check(got==list(w),f"{text}: {' '.join(NAMES.get(m,str(m)) for m in got)}{'' if got==list(w) else ', not '+' '.join(NAMES.get(m,str(m)) for m in w)}"); return L
    await g.press('triangle'); await asyncio.sleep(2.6)
    if part=='combos':
        await want('tri tri@40 tri@40 tri@40',MID,MID,MID); await want('cir cir@40 tri@40',HIGH,HIGH,MID)
        await want('tri+cir',N(7)); await want('tri tri+cir@40 tri@64',MID,N(7),N(8),MID); await want('tri+cir cir@64 cir@40',N(7),N(9),HIGH,HIGH)
        await want('cir tri+cir@40 cir@64 tri@40',HIGH,N(7),N(9),HIGH) # the third is the last
        await want('tri cross@40 cross@22 cross@22 cross@22',MID,BACK,BACK,BACK); await want('tri left+cross@40',MID,LEFT); await want('tri right+cross@40',MID,RIGHT)
        await want('cross tri@24',BACK,MID); await want('cross cir@24',BACK,HIGH); await want('cross tri+cir@24',BACK,N(7))
        L=await want('sel =1.6 tri',CHARGE,RUN,END); await want('sel =1.2 cir',CHARGE,RUN,END); await want('sel =1.2 cross',CHARGE,RUN,STOP); await want('sel =.9 r =.4 cross',CHARGE,RUN,STOP)
        await want('tri +r tri+cir@40 -r =1.1 cross',MID,CHARGE,RUN,STOP)
    elif part=='guard':
        await want('+r =.7 tri =.9 -r',UP,POSE,POKE,POSE,DOWN); await want('+r =.7 cir =.35 -r',UP,POSE,N(0x14),N(0x16),HIGH); await want('+r =.7 cir =2 -r',UP,POSE,N(0x14),N(0x15))
        await want('+r+cir =.3 -r',UP,N(0x14),N(0x16),HIGH); await want('tri +r cir@40 =.3 -r',MID,N(0x14),N(0x16),HIGH)
        await want(f'+r =.7 +up tri =.9 -up -r',UP,POSE,1011,N(0x11),POSE,DOWN)
        await want(f'+r =.7 +up tri tri@{N(0x11)}/34 tri@{N(0x12)}/36 -up -r',UP,POSE,1011,N(0x11),N(0x12),N(0xD),MID)
        await want('+r =.7 cross -r',UP,POSE,BACK); await want('+r =.7 tri+cir =.5 -r =.7 cross',UP,POSE,CHARGE,RUN,STOP)
        await want('+r =.7 !20 =.6 -r',UP,POSE,HIT,POSE,DOWN); await want('+r =.7 !45 =1.6 -r',UP,POSE,PUSHED,POSE,DOWN)
        await want('+r =.7 cir =.2 !20 =.3 -r',UP,POSE,N(0x14),N(0x17),HIGH); await want('+r =.7 cir =.2 !45 =.3 -r',UP,POSE,N(0x14),N(0x1B),HIGH)
        await want('+r =.7 cir =.2 !60 =1.5 -r',UP,POSE,N(0x14),N(0x19),POSE,DOWN)
        await want('+r =.7 +up cir =.2 !20 =.3 -r -up',UP,POSE,1011,N(0x14),N(0x1A),MID); await want('+r =.7 +up cir =.2 !45 =.3 -r -up',UP,POSE,1011,N(0x14),N(0x18),MID)
    else:
        r=await g.ask('cpu.breakpoint.add',address=0x0890E1A8,enabled=False,log=True,logFormat='VOICE {a2:x}'); assert r['event']!='error',r # __sceSasSetVoice
        for c in ('tri+cir tri@64','tri+cir cir@64',f'+r =.7 +up tri tri@{N(0x11)}/34 tri@{N(0x12)}/36 -up -r','+r =.7 cir =2 -r','+r =.7 cir =.3 -r','+r =.7 cir =.2 !20 =.3 -r','+r =.7 cir =.2 !45 =.3 -r',
            '+r =.7 cir =.2 !60 =1.5 -r','+r =.7 +up cir =.2 !20 =.3 -r -up','+r =.7 +up cir =.2 !45 =.3 -r -up'): await play(c)
        await g.ask('cpu.breakpoint.remove',address=0x0890E1A8)
        for k,n in {7:4,8:1,9:1,0x11:3,0x12:3,0x14:3,0x15:4,0x16:1,0x17:1,0x18:2,0x19:2,0x1A:1,0x1B:2}.items(): check(len(heard.get(N(k),()))>=n,f"{NAMES[N(k)]}: {len(heard.get(N(k),()))} different recordings, at least {n}")
        for name,ks in {'LANCE_64':(0x15,),'LANCE_66':(0x17,0x18,0x1A,0x1B),'LANCE_HUNTER_8':(0x11,)}.items():
            for k in ks: got=sorted(ours[a] for a in heard.get(N(k),()) if a in ours); check(got==[name],f"{NAMES[N(k)]}: of Portable 3rd's own it plays {got}")
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
