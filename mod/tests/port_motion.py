# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""Moves of the Switch Axe of Portable 3rd in the running Freedom Unite: a trial, written into the memory of the game.
    uv run mod/tests/port_motion.py <port> [folder for pictures]
The hunter must hold the weapon of the save state `quest` (sword and shield): its motion file is redirected.
Motion numbers: 1000 + n legs, 1100 + n body (tables 0, 1); 1400 + n, 1500 + n (tables 4, 5) attacks."""
import sys,glob,asyncio,pathlib; ROOT=pathlib.Path(__file__).resolve().parents[2]; sys.path.insert(0,str(ROOT/'mod/tools')); from drive import *
import mhdata as M, motion as mo
FREE=0x9DC0000 # zeros in a quest; not proven to be free for good
SWAP={('0',1):'0:01',('0',2):'0:02',('0',3):'0:03',('0',4):'0:04',('4',1):'1:06',('4',2):'1:02',('4',3):'1:01',('4',5):'1:07'} # (table, slot) of FU: motion of P3
def converted():
    iso=next(p for p in ROOT.glob('*.iso') if '3rd' in p.name); b,p3=mo.load(iso,1421); L=dict(mo.whole(b,p3))
    return {k:(L[v],mo.to_fu(L[v])) for k,v in SWAP.items()}
async def inject(g):
    F=M.Data(next(p for p in ROOT.glob('*.iso') if 'Unite' in p.name)); b=F.read(3401); T=mo.tables(b,False); o=T[0][1]; base=None
    for a in range(0x9000000,0x9800000,0x100000):
        k=(await g.rd(a,0x100200)).find(b[o:o+256])
        if k>=0: base=a+k-o; break
    if base is None: raise SystemExit('the motion file of sword and shield is not in memory')
    await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.3); at=FREE
    for (t,n),(src,m) in converted().items():
        for half,bones in ((0,m[:9]),(1,m[9:])):
            raw=mo.write_fu(bones); await g.wr(at,raw)
            slot=struct.unpack_from('<I',b,8*(int(t)+half)+4)[0]+4*n; await g.wr(base+slot,struct.pack('<I',at-base)); at+=len(raw)+15&~15
    await g.ws.send('{"event":"cpu.resume"}'); await asyncio.sleep(.3); print('file at',hex(base),'motions use',hex(at-FREE)); return base
async def f(g):
    await inject(g); m=await g.me()
    async def film(name,button,n,gap):
        if button: await g.press(button,4)
        seen=[]
        for i in range(n):
            r=await g.rd(m+0x298,2); a=struct.unpack('<2H',await g.rd(m+0x324,4)); fr=struct.unpack('<f',await g.rd(m+0x90,4))[0]; seen.append((r.hex(),a[0],round(fr)))
            if len(sys.argv)>2:
                try: await g.shot(f'{sys.argv[2]}/{name}{i}.png')
                except KeyError: pass
            await asyncio.sleep(gap)
        print(name,seen); await asyncio.sleep(2)
    await film('draw','triangle',6,.12); await film('idle',None,1,.1); await film('triangle','triangle',8,.2); await film('circle','circle',8,.2)
if __name__=='__main__': asyncio.run(run(f,sys.argv[1]))
