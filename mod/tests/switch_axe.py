# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe (model and moves of Portable 3rd) as the hunter's weapon, in the training quest.
    uv run mod/tests/switch_axe.py <port> [folder for pictures]
Start from the save state `school`. Needs build/new_files/3915.bin in the ISO (mod/README.md). The state holds the old
file table, so the one of the ISO is written over it; the record of the hunter's sword gets the model of the Switch Axe."""
import sys,asyncio; from drive import *; import port_motion as pm, mhdata as M
MODEL,RECORD=507,464 # a model number no weapon uses, file MODEL + 0xD50; record of the hunter's sword
def table():
    a=M.Data(next(p for p in pm.ROOT.glob('*.iso') if 'Unite' in p.name))
    with open(pm.ROOT/'build/mhfu-mod.iso','rb') as f: f.seek(a.base); return a.decrypt(f.read(0x6840+M.SIZE_BYTES),0)
async def f(g):
    h=table(); assert await patch(g,True); q=await g.u32(0x89CC434)
    await g.wr(q+0x2AC0,h[:0x6840]); await g.wr(q+0x1140,h[0x6840:])
    await g.wr(0x8978488+MODEL,b'\4'); await g.wr(0x8959FCC+24*RECORD,struct.pack('<H',MODEL)) # type: sword and shield
    for b in ('cross','cross','left','cross'): await g.press(b); await asyncio.sleep(1.1)
    await asyncio.sleep(10); await g.press('circle'); await asyncio.sleep(1.5)
    x=await g.me(); a=await g.rd(x+0x90,4); await asyncio.sleep(.2); alive=a!=await g.rd(x+0x90,4)
    want=(pm.ROOT/f'build/new_files/{MODEL+0xD50}.bin').read_bytes()[0x20:0x60]; ptr=await g.u32(x+0xF60); ok=ptr>>24 in (8,9) and await g.rd(ptr,64)==want
    print('ok  ' if alive else 'FAIL','the quest runs'); print('ok  ' if ok else 'FAIL','the hunter holds the model of the Switch Axe')
    await pm.inject(g)
    async def shot(n):
        if len(sys.argv)>2: await g.shot(f'{sys.argv[2]}/{n}.png')
    await shot('back'); await g.press('triangle'); await asyncio.sleep(2.6); await shot('drawn'); await g.press('triangle'); await asyncio.sleep(.3)
    m=struct.unpack('<2H',await g.rd(x+0x324,4)); print('ok  ' if m==(1401,1501) else 'FAIL','triangle attacks',m); await shot('attack')
if __name__=='__main__': asyncio.run(run(f,sys.argv[1]))
