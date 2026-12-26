# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The wild swings of the Switch Axe go round without a seam: frames 0-102 once, then 24-102 again and again while circle is tapped.
    uv run mod/tests/wild_swing.py <port> [p3]      state `school`; p3: the same measured in Portable 3rd, state `p3_axe`"""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    p3=len(sys.argv)>2; bad=0; now=asyncio.get_running_loop().time
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    if p3: x=0x9541310; M,F,B=x+0x18E,x+0xF74,1100; await g.press('rtrigger'); await asyncio.sleep(3) # to the axe
    else:
        assert await patch(g,True); await files(g); await lend(g,2); x=await school(g); M,F,B=x+0x324,x+0x90,1400
        await g.press('triangle'); await asyncio.sleep(3)
    await g.ask('game.speed.set',percent=50)
    async def look(): # in one piece, or the frame can be that of the next motion
        a=min(M,F); r=await g.rd(a,max(M,F)-a+4); return struct.unpack_from('<H',r,M-a)[0]-B,struct.unpack_from('<f',r,F-a)[0]
    async def send(b,on): await g.ask('input.buttons.send',buttons={k:on for k in b.split('+')})
    async def swing(seconds,then=None):
        """rising slash, circle, then circle again and again; the (motion, frame) seen"""
        L=[]; t0=None; down=False; nxt=now()+.2; started=now(); await send('triangle+circle',True)
        while now()-started<seconds+14:
            q=await look(); t=now()
            if not L or q!=L[-1]: L.append(q)
            if q[0]==3 and t0 is None and now()-started>.4 and q[1]<45: await send('triangle+circle',False)
            if q[0]==5 and t0 is None: t0=t
            if t0 and t-t0>seconds:
                await send('circle',False)
                if then: await send(then,True); await asyncio.sleep(.15); await send(then,False)
                break
            if (q[0]==3 and q[1]>=45 or q[0]==5) and t>=nxt: down=not down; await send('circle',down); nxt=t+.12
            await asyncio.sleep(.004)
        end=now()+9
        while now()<end:
            q=await look()
            if q!=L[-1]: L.append(q)
            if L[-1][0]<0 or L[-1][0]>0x40: break
            await asyncio.sleep(.004)
        return L
    def rounds(L):
        w=[b for a,b in L if a==5]; return [(round(a),round(b)) for a,b in zip(w,w[1:]) if b<a-1]
    L=await swing(11); r=rounds(L); seen=list(dict.fromkeys(a for a,_ in L)); print('    goes back at',r)
    check(len(r)>=2 and all(a>=96 and 23<=b<=32 for a,b in r),'every round goes on behind the start of the motion')
    check(6 in seen and 0<=seen.index(6),f'and ends with the motion 0x6: {[hex(a) for a in seen if 0<=a<0x40]}')
    if p3: return bad
    await asyncio.sleep(3); L=await swing(6,'triangle'); seen=list(dict.fromkeys(a for a,_ in L)); check(0x24 in seen and 1 in seen,f'triangle leaves it with a chop: {[hex(a) for a in seen if 0<=a<0x40]}')
    await asyncio.sleep(3); await g.wr(x+0x55A,struct.pack('<h',260)); L=await swing(14); seen=list(dict.fromkeys(a for a,_ in L)); check(6 in seen or 7 in seen,f'it ends without stamina: {[hex(a) for a in seen if 0<=a<0x40]}, rounds {len(rounds(L))}')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
