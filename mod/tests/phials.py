# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The phials of the Switch Axe: the same cut into a held Popo with an axe of each kind, in both modes. The blow itself (power, flags of the element or
status, its value, stun) and the damage; expected is what the same axe has in Portable 3rd (power 23 slash and 32 cut there, too; read in its attacks).
    uv run mod/tests/phials.py <port> [axe ..]     from the save state `popo` (mod/play.sh states); axes 1-71 of Portable 3rd"""
import sys,asyncio,collections; from drive import *
# axe: name, then what a blow of the sword has: power, flag, value, stun; and the flag, value of the axe mode
AXES={2:('power',38,0,0,0,0,0),15:('element: ice 20',32,0x80,25,0,0x80,20),5:('element: poison 10',32,2,12,0,2,10),29:('paralysis, hidden 17',32,4,17,0,0,0),
    68:('dragon, hidden 15',32,0x100,15,0,0,0),40:('exhaust',32,0,0,5,0,0),12:('poison, hidden 24',32,2,24,0,0,0)}
async def f(g):
    bad=0; assert await current(g); x=await g.me(); popo=await Popo().start(g,x); table=ours('axe_records'); q=await g.u32(0x9C18FD0)
    await g.press('circle'); await asyncio.sleep(1); own=struct.unpack('<H',await g.rd(x+0x4EA,2))[0]
    for n in [int(a) for a in sys.argv[2:]] or AXES:
        name,strong,flag,value,stun,flag0,value0=AXES[n]; r=await g.rd(table+24*(1150+n),24); await g.wr(table+24*own,r[:10]+(70).to_bytes(2,'little')+bytes(2)+r[14:]); await g.wr(x+0x5F5,r[19:20])
        for mode in (0,1):
            blows=collections.Counter(); hurt=collections.Counter(); seen=set()
            async def look(m,t):
                o=await g.u32(q+0x502C)
                if 0x8800000<o<0xA000000:
                    b=await g.rd(o,0xE0)
                    if b[0x14] and b[0xD]>=0x70 and b[0x2B]>>6==0: blows[b[0x1E],struct.unpack_from('<H',b,0x28)[0]&0x1F7,b[0x2A],b[0x30]]+=1
            for _ in range(12):
                if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(2.8)
                await g.wr(x+0x1140,struct.pack('<h',100))
                if (await g.rd(x+0x7C5,1))[0]!=mode: await g.press('rtrigger'); await asyncio.sleep(2.6); await g.wr(x+0x1140,struct.pack('<h',100))
                await g.wr(x+0x10F2,struct.pack('<h',149)); await g.wr(x+0x5F2,b'\2'); _,lost=await popo.attack('triangle' if mode else 'circle',look=look)
                for _,v in lost: hurt[v]+=1
                want=(strong,flag,value,stun) if mode else (23,flag0,value0,0); plain=(want[0],0,0,0) if flag&7 or flag0&7 or stun else want
                if want in blows and sum(hurt.values())>2: break
            ok=want in blows and set(blows)<={want,plain}; bad+=not ok
            print('ok  ' if ok else 'FAIL',f'axe {n}, {name}: {"sword" if mode else "axe"}, blows (power, flags, value, stun) {sorted(blows)}, damage {dict(hurt)}',flush=True)
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
