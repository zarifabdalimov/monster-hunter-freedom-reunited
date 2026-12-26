# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The gunlance of Portable 3rd (mod/src/gunlance.c) in the training quest: the combos, how far they go, the magazine, the sounds. Two minutes.
    uv run mod/tests/gunlance.py <port> [moves|sounds]
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py. The distances and frames are those of the original."""
import sys,asyncio,re; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; import sound,mhdata
from switch_axe_sound import Log,SET_VOICE
from more_sounds import more_sounds
RECORD=114
async def f(g):
    g=Log(g.ws); bad=0; part=sys.argv[2] if len(sys.argv)>2 else ''
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g); home=await g.pos()
    model,=struct.unpack('<H',await g.rd(x+0x534,2)); check((await g.rd(x+0x1E8,1))[0]==9,f'the hunter has a gunlance, model {model}')
    await g.press('triangle'); await asyncio.sleep(2.6)
    async def go(*b,n=5,cool=0):
        await g.wr(x+0x67C,bytes([n])); await g.wr(x+0x672,struct.pack('<h',cool)); await g.wr(x+0x5F2,b'\3'); await g.wr(x+0x10F2,struct.pack('<h',200)); await g.wr(x+0x55A,struct.pack('<h',600))
        return await moves(g,x,*b,home=home)
    async def combo(want,*b,far=None,left=None,**k):
        """want: motions of P3 1:xx; far: how far the hunter ends from the start; left: shells"""
        for _ in range(2): # a press can come too late
            got,d,_=await go(*b,**k); got=[m-1400 for m in got if m!=1418]; n=(await g.rd(x+0x67C,1))[0]; ok=got==list(want) and (far is None or abs(d-far)<25) and left in (None,n)
            if ok: break
        check(ok,f"{' '.join(b)}: {[f'{m:x}' for m in got]}, {d:.0f} away, {n} shells"+('' if ok else f', not {[f"{m:x}" for m in want]}, {far}, {left}'))
    Q=('circle','circle@40'); S=(*Q,'triangle@50')
    if part!='sounds':
        await combo((0x16,1),'circle',far=73,left=4); await combo((0x16,1,0x1B),*Q,far=58,left=5)
        await combo((0x16,1,0x1B,1,0x1B),*Q,'circle@54','circle@40',far=113,left=5) # without end
        await combo((5,0x20,1),'triangle','rtrigger+circle~.2@40',far=20,left=4); await combo((5,0x20,1,0x20,1),'triangle','rtrigger+circle~.2@40','rtrigger+circle~.2@57',far=49,left=3)
        await combo((0x16,1,0x1B,0x1C),*S,far=65,left=5); await combo((0x16,1,0x1B,0x1C,0x1D),*S,'circle@96',left=0)
        await combo((5,0x1E,0x1C),'triangle','triangle@40','-@8','triangle@44',left=5); await combo((5,6,0x1F,0x1C),'triangle','triangle+circle@40','triangle@60',left=5)
        await combo((0x16,1,0x1B,0x1C,0x23,8),*S,'triangle+circle@84',left=5); await combo((0x16,1,0x1B,0x1C,0x24,0xA),*S,'triangle+circle@84',cool=900,left=5)
        await combo((5,0x1E,0x1C,0x24,0xA),'triangle','triangle@40','-@8','triangle@44','circle@96',n=0,left=0)
        await combo((6,0x22,3,0x22,3),'triangle+circle','rtrigger+circle~.2@50','rtrigger+circle~.2@57',left=3); await combo((9,0x25,1),'up+triangle','circle@30',left=4)
        await combo((9,2,0x21,2),'up+triangle','circle@82','rtrigger+circle~.2@34',left=3)
        # what was there before
        await combo((5,1),'triangle','triangle@40','-@8','circle@44',far=124,left=4) # the stab twice; await combo((6,0x15,0x10),'triangle+circle','triangle@50','triangle@46',left=5); await combo((9,5),'up+triangle','triangle@82',left=5)
        await g.wr(x+0x67C,b'\0'); await combo((5,0xA),'triangle','circle@40',n=0,left=0)
        await g.wr(x+0x67C,b'\0'); await g.ask('input.buttons.send',buttons={'rtrigger':True}); await asyncio.sleep(1); await g.press('circle'); await asyncio.sleep(1); await g.ask('input.buttons.send',buttons={'rtrigger':False}); await asyncio.sleep(3)
        check((await g.rd(x+0x67C,1))[0]==5,'guard and circle: all shells reloaded')
    if part!='moves':
        D=mhdata.Data(next(p for p in ROOT.glob('*.iso') if 'Unite' in p.name)); h,r=struct.unpack('<HH',await g.rd(0x89A989C+4*model,4)); P,smp,rec=sound.parse(D.read(h)); raw=D.read(r); tab=D.read(sound.TABLE); play={}
        for i in range(1,32):
            e=tab[16+32*i:][:32]
            for s in P[e[6]][1] if e[6] in P else ():
                if s[2]<=e[7]<=s[3]: o=rec[struct.unpack_from('<H',smp[struct.unpack_from('<H',s,12)[0]],10)[0]]; play.setdefault(raw[o[0]:o[0]+64],set()).add(i)
        r=await g.ask('cpu.breakpoint.add',address=SET_VOICE,enabled=False,log=True,logFormat='VOICE {a2:x} {a3:x}'); assert r['event']!='error',r
        new=await more_sounds(g,9,check); own={'slam':['HUNTER_15','HUNTER_98'],'full burst':['HUNTER_15','HUNTER_98','68'],'stabs, slam':['HUNTER_15','HUNTER_98'],'wyvern fire':['HUNTER_15','HUNTER_98','HUNTER_8','71'],'no shell':['HUNTER_15','HUNTER_98']}
        for name,b,want in (('quick reload',Q,(5,7,5)),('charge',('triangle','rtrigger+circle~.2@40'),(5,0x1C,0xD)),('slam',S,(3,0xB,5)),('full burst',(*S,'circle@96'),(3,0xD,0xD,5)),
                            ('stabs, slam',('triangle','triangle@40','-@8','triangle@44'),(3,0xB,5)),('wyvern fire',(*S,'triangle+circle@84'),(0xA,0x1C)),('no shell',('triangle','triangle@40','-@8','triangle@44','circle@96'),(3,0xA))):
            g.lines.clear(); await go(*b,n=0 if name=='no shell' else 5); got=[]; other=0; mine=[]
            for _,l in g.lines:
                a=int(re.findall(r'VOICE\W+(?:0x)?([0-9a-fA-F]+)',l)[0],16); k=play.get(await g.rd(a,64)) if 0x8800000<=a<0xA000000 else None
                if a in new: mine.append(new[a][9:])
                elif k: got.append(k)
                else: other+=1
            i=0
            for w in want: i=next((j+1 for j in range(i,len(got)) if w in got[j]),99)
            check(i<=len(got),f"{name}: sounds {' '.join('/'.join(f'{v:x}' for v in sorted(k)) for k in got)} and {other} of the voice and the steps; wanted {[f'{w:x}' for w in want]}")
            check(mine==own.get(name,[]),f'{name}: of Portable 3rd its own {mine}'+('' if mine==own.get(name,[]) else f', wanted {own.get(name,[])}'))
        await g.ask('cpu.breakpoint.remove',address=SET_VOICE)
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
