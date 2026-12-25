# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets"]
# ///
"""Talk to PPSSPP's remote debugger.   uv run mod/tools/ppsspp.py <port> <command> ...

  raw <event> [json]        send any event, print the reply
  read <hex addr> <bytes>   hex dump of memory
  shot <file.png>           picture of the screen
  press <button> [frames]   cross, circle, start, up, ...
  hold <button> [-<button>]  press without release; - releases
  stick <x> <y>             -1 to 1, stays until changed
  write <hex addr> <hex bytes>
  pause | resume
  wait <seconds>
Several commands can follow each other, separated by --
"""
import asyncio, base64, json, sys, websockets
import websockets.asyncio.messages
websockets.asyncio.messages.MAX_FRAGMENTS = 1 << 20  # a screenshot comes in thousands of pieces

async def ask(ws, event, **kw):
    await ws.send(json.dumps({"event": event, "ticket": event, **kw}))
    while True:
        r = json.loads(await asyncio.wait_for(ws.recv(), 20))
        if r.get("ticket") == event: return r

async def main():
    groups, cur = [], []
    for a in sys.argv[2:]:
        if a == "--": groups.append(cur); cur = []
        else: cur.append(a)
    groups.append(cur)
    if len(sys.argv) < 3: raise SystemExit(__doc__)
    async with websockets.connect(f"ws://127.0.0.1:{sys.argv[1]}/debugger", subprotocols=["debugger.ppsspp.org"], max_size=None) as ws:
        for cmd, *a in groups:
            if cmd == "raw": print(json.dumps(await ask(ws, a[0], **(json.loads(a[1]) if len(a) > 1 else {})))[:3000])
            elif cmd in ("pause", "resume"):  # these have no direct reply
                await ws.send(json.dumps({"event": "cpu.stepping" if cmd == "pause" else "cpu.resume"})); await asyncio.sleep(0.2)
            elif cmd == "read":
                r = await ask(ws, "memory.read", address=int(a[0], 16), size=int(a[1])); print(base64.b64decode(r["base64"]).hex(" ", 4) if "base64" in r else r)
            elif cmd == "shot":
                await ws.send(json.dumps({"event": "cpu.stepping"})); await asyncio.sleep(0.3)  # it must be paused
                r = await ask(ws, "gpu.buffer.screenshot", type="uri")
                await ws.send(json.dumps({"event": "cpu.resume"})); await asyncio.sleep(0.1)
                if "uri" in r: open(a[0], "wb").write(base64.b64decode(r["uri"].split(",", 1)[1])); print("saved", a[0], r.get("width"), r.get("height"))
                else: print(r)
            elif cmd == "press": print((await ask(ws, "input.buttons.press", button=a[0], duration=int(a[1]) if len(a) > 1 else 4)).get("event"))
            elif cmd == "stick": await ask(ws, "input.analog.send", x=float(a[0]), y=float(a[1]), stick="left")
            elif cmd == "hold": await ask(ws, "input.buttons.send", buttons={b.lstrip("-"): not b.startswith("-") for b in a})
            elif cmd == "write": await ask(ws, "memory.write", address=int(a[0], 16), base64=base64.b64encode(bytes.fromhex(a[1])).decode())
            elif cmd == "wait": await asyncio.sleep(float(a[0]))
            else: raise SystemExit(__doc__)
asyncio.run(main())
