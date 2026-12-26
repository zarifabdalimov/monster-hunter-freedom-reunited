# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""For the tests of the weapons: are the sounds of Portable 3rd (mod/src/more_sounds.h) in the bank of the hunter, and which address does
the sound chip get for each. The recordings are compared with those on the disc of Portable 3rd, not with our own files.
Alone it changes the weapon and loads the bank again as the start of a quest does, also for a second hunter; half a minute, state `school`:
    uv run mod/tests/more_sounds.py <port>"""
import sys,re,asyncio,struct; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; import sound,mhdata
async def more_sounds(g,kind,check,slot=2):
    """{address: name} of the numbers a weapon of this type has got; call it when the weapon is loaded"""
    p3=mhdata.Data(next(p for p in ROOT.glob('*.iso') if '3rd' in p.name)); want=sound.wanted((ROOT/'mod/src/more_sounds.h').read_text())[kind]
    names=[f"{sound.WEAPONS[kind][0]}_{'HUNTER_'*c}{n}" for n,c in want]; r={}
    o=await g.u32(0x8A62D84); head,table,base=struct.unpack('<3I',await g.rd(o+0x18+20*slot,12)); h=await g.rd(head,0x1000); t=await g.rd(table,0x800)
    n=struct.unpack_from('<I',t,12)[0]; ok=h[:4]==b'Head' and n==sound.OURS+len(want); wrong=[]
    if ok:
        P,S,V=sound.parse(h)
        for k,(number,common) in enumerate(want):
            e=t[16+32*(sound.OURS+k):][:32]; there=[x[3] for x in sound.of_p3(p3,kind,number,common)[1]]
            here=[(V[struct.unpack_from('<H',S[struct.unpack_from('<H',s,12)[0]],10)[0]],s) for s in P[e[6]][1] if s[2]<=e[7]<=s[3]]
            got=[((v[0]+base)&0xFFFFFFFF,v[1]) for v,_ in here]
            if [await g.rd(a,size) for a,size in got]!=there or any(S[struct.unpack_from('<H',s,12)[0]][5]!=e[7] for _,s in here): wrong.append(names[k]) # another note would change the pitch
            r|={a:names[k] for a,_ in got}
    check(ok and not wrong,f"the bank of the hunter has the recordings of Portable 3rd: {', '.join(names)}"+(f'; WRONG: {wrong}, {n} numbers' if wrong or not ok else '')); return r

WEAPON={0:1,2:55,3:103,4:156,6:220,7:0,9:114} # a record of each type
async def call(g,function,*args,at=0x88D6B00):
    """calls a function of the game from the start of one that runs every frame; returns v0"""
    async def stop():
        await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.15); await g.ask('cpu.breakpoint.add',address=at,enabled=True); await g.ws.send('{"event":"cpu.resume"}')
        for _ in range(100):
            await asyncio.sleep(.03); r=await g.ask('cpu.status')
            if r['stepping'] and r['pc']==at: break
        else: raise SystemExit('the game does not come by')
        await g.ask('cpu.breakpoint.remove',address=at); r=(await g.ask('cpu.getAllRegs'))['categories'][0]; return dict(zip(r['registerNames'],r['uintValues']))
    old=await stop()
    for n,v in (*zip(('a0','a1','a2','a3'),args),('ra',at),('pc',function)): await g.ask('cpu.setReg',category=0,name=n,value=v)
    await g.ws.send('{"event":"cpu.resume"}'); r=await stop(); assert r['sp']==old['sp']
    for n,v in old.items():
        if n not in ('zero','pc'): await g.ask('cpu.setReg',name=n,value=v)
    await g.ws.send('{"event":"cpu.resume"}'); return r['v0']
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,WEAPON[3]); await school(g); await more_sounds(g,3,check); o,game=await g.u32(0x9A4F0C4),await g.u32(0x89CC438)
    has=sound.wanted((ROOT/'mod/src/more_sounds.h').read_text()); one=await g.rd(game+0x30,0x8C)
    async def load(hunter,kind):
        """the weapon of a hunter becomes one of this type, then the game loads the bank"""
        b=bytearray(one); b[0x31]=5; b[0x32:0x34]=struct.pack('<H',WEAPON[kind]); await g.wr(game+0x30+0x8C*hunter,bytes(b))
        await g.wr(o+0x24+4*hunter,bytes(4)); await call(g,0x88DBF3C,o,hunter); music=await g.u32(0x8A62D8C)
        for _ in range(40):
            if not await g.u32(music+0x8B94): break
            await asyncio.sleep(.1)
        else: check(False,'the bank is never ready')
    for hunter,kind in ((0,9),(0,7),(0,3),(1,9),(1,3),(2,9),(3,3)):
        await load(hunter,kind); print(f'hunter {hunter+1}, {sound.WEAPONS[kind][0]}:')
        if kind in has: await more_sounds(g,kind,check,2+hunter)
        else: a=await g.u32(await g.u32(0x8A62D84)+0x18+20*(2+hunter)+4); n=await g.u32(a+12); check(n==sound.OURS,f'the table has the {n} numbers of the game')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
