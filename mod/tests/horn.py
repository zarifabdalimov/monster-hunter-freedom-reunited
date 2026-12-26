# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The hunting horn of Portable 3rd (mod/src/horn.c) in the training quest: attacks and combos, notes, songs, playing again.
    uv run mod/tests/horn.py <port> <part 1-4>    a part takes about a minute; they can run at the same time
Start from the save state `school`, with the ISO that has the files of mod/tools/new_moves.py. The numbers are those of the motions of P3, 11xx."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
RECORD=294 # its notes are 1 (triangle), 3 (circle, SELECT), 5 (both)
OLD={1:1,2:2,3:3,4:4,5:8,6:9,7:0xA,9:0x18,0xA:0x19,0xC:0xB,0xD:0x11,0xE:0x12,0xF:0x13,0x12:0x1A,0x13:0x1B,0x14:0x2B,0x16:0x1C,0x17:0x1D,0x18:0x2C} # places that this game has already
ENDS={9:[0x12,0x11],8:[0x11],0xA:[0x13,0x11]}
async def f(g):
    bad=0; part=int(sys.argv[2])
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    assert await patch(g,True); await files(g); await lend_record(g,RECORD); x=await school(g); home=await g.pos()
    check((await g.rd(x+0x1E8,1))[0]==8,'the hunter has a horn')
    p3=lambda m: OLD.get(m-1400,m-1400-0x20); show=lambda m: ' '.join('%x'%k for k in m)
    staff=lambda: g.rd(x+0x1102,5); level=lambda: g.rd(x+0x5F7,1)
    async def combo(want,*b,notes=None,far=None):
        await g.wr(x+0x1102,bytes(9)); await g.wr(x+0x55A,struct.pack('<h',600)); last=[b'']; levels=[]; t0=await g.rd(x+0x5F7,1)
        async def look(m,t):
            s=await staff(); last[0]=max(last[0],s,key=lambda v:v[0] if v else -1)
            v=(await level())[0]
            if v!=(levels[-1] if levels else t0[0]): levels.append(v)
        got,d,_=await moves(g,x,*b,home=home,look=look); got=[p3(m) for m in got]; ok=got==list(want) and (notes is None or last[0][1:1+len(notes)]==bytes(notes)) and (far is None or abs(d-far)<=20+far*.1)
        check(ok,f"{' '.join(b)}: {show(got)}{'' if got==list(want) else ', not '+show(want)}, {d:.0f} away{'' if far is None else f' (P3 {far})'}, staff {last[0][1:].hex() if last[0] else ''}"); return levels
    await g.press('triangle'); await asyncio.sleep(3)
    if part==1: # each attack alone: note, travel of P3; what may follow, one line of P3 each
        for b,m,n,d in (('triangle',2,1,10),('circle',1,3,6),('select',4,3,2),('triangle+circle',7,5,317),('up+triangle',6,1,190),('up+triangle+circle',3,5,35)): await combo((m,),b,notes=(n,),far=d)
        await combo((2,6),'triangle','triangle@70',notes=(1,1),far=164); await combo((2,1),'triangle','circle@70',notes=(3,1)); await combo((1,4),'circle','circle@60'); await combo((1,2),'circle','triangle@60')
        await combo((1,3),'circle','up+triangle+circle@60'); await combo((4,1),'select','select@30'); await combo((4,7),'select','triangle+circle@30')
    if part==2:
        for b,w in (('triangle',(6,0x24,0x25,2)),('circle',(6,0x24,1)),('select',(6,0x24,0x26,4)),('triangle+circle',(6,0x24,0x28,7)),('up+triangle+circle',(6,0x24,0x26,3))): await combo(w,'up+triangle',b+'@60')
        for b,w in (('triangle',(3,0x20,2)),('up+triangle',(3,0x22,6)),('circle',(3,0x1F,1)),('select',(3,0x21,4)),('triangle+circle',(3,0x23,7))): await combo(w,'up+triangle+circle',b+'@90')
        await combo((7,3),'triangle+circle','triangle+circle@90'); await combo((7,1),'triangle+circle','circle@90')
    if part==3: # R: the swing after each attack without a song, then a song, stopped by a roll, and its strength when it is played again
        for b,w in (('circle@90',(1,0xB,0x11)),('select@54',(4,0xF,0x13,0x11)),('triangle+circle@76',(7,0x10,0x13,0x11)),('up+triangle+circle@132',(3,0xE,0xD,0x12,0x11)),('up+triangle@84',(6,0xD,0x12,0x11))): b,t=b.split('@'); await combo(w,b,'rtrigger@'+t)
        await g.wr(x+0x5F7,b'\0'); await g.wr(x+0x6A0,bytes(2))
        v=await combo((2,6,0xD,9,0x12,0x11),'triangle','triangle@70','-@10','rtrigger@80'); check(v==[1],f'the song works once: {v}'); check((await staff())[0]==0,'the staff is empty')
        await combo((2,6,0xD,9),'triangle','triangle@70','-@10','rtrigger@80','-@110','cross@68')
        await g.wr(x+0x5F7,b'\0'); await g.wr(x+0x6A0,bytes(2))
        v=await combo((2,6,0xD,9,0x2B,0x17,0x10,0xA,0x13,0x11),'triangle','triangle@70','-@10','rtrigger@80','-@110','rtrigger@68'); check(v==[1,2],f'played again it is stronger: {v}')
    if part==4: # playing again: three places, with the stick, a short song and a long one
        F=('triangle','triangle@70','-@10','rtrigger@80','-@110'); S=('up+triangle','triangle@60','-@80','rtrigger@94','-@110'); L=('triangle+circle','circle@90','triangle@60','-@80','rtrigger@94','-@110')
        await combo((2,6,0xD,9,0x1B,0x19,8,0x11),*F,'left+rtrigger@68'); await combo((2,6,0xD,9,0x1A,0x18,8,0x11),*F,'right+rtrigger@68')
        await combo((6,0x24,0x25,2,0xB,8,0x17,0x10,0xA,0x13,0x11),*S,'rtrigger@68')
        await combo((7,1,2,0xB,8,0x14,0x17,0x10,0xA,0x13,0x11),*L,'rtrigger@68'); await combo((7,1,2,0xB,8,0x14,0x2A,0x19,8,0x11),*L,'left+rtrigger@68')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
