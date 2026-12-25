// Headless Ghidra pre-script: map MWo3 overlays into the BOOT.BIN program so cross references resolve.
// Args: overlay file paths. The 0x40-byte header is loaded into memory too.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.mem.*;
import java.io.File;
import java.nio.*;
import java.nio.file.*;
public class AddOverlays extends GhidraScript {
  public void run() throws Exception {
    Memory m = currentProgram.getMemory();
    for (String a : getScriptArgs()) {
      byte[] b = Files.readAllBytes(new File(a).toPath());
      ByteBuffer h = ByteBuffer.wrap(b).order(ByteOrder.LITTLE_ENDIAN);
      if (h.getInt(0) != 0x336F574D) throw new Exception("not an MWo3 overlay: " + a);
      String n = new File(a).getName().replace(".ovl", "");
      int text = h.getInt(12), data = h.getInt(16), bss = h.getInt(20);
      Address base = toAddr(Integer.toUnsignedLong(h.getInt(8)));
      int end = Math.min(b.length, 0x40 + text + data);
      block(m, n + ".hdr", base, b, 0, 0x40, false);
      block(m, n + ".text", base.add(0x40), b, 0x40, 0x40 + text, true);
      block(m, n + ".data", base.add(0x40 + text), b, 0x40 + text, end, false);
      if (bss > 0) uninit(m, n + ".bss", base.add(end), bss);
      // Call targets inside the overlay are certain function starts.
      int made = 0;
      for (int o = 0x40; o < 0x40 + text; o += 4) {
        int x = h.getInt(o);
        if ((x >>> 26) != 3) continue;
        Address t = toAddr(0x08000000L | ((x & 0x3ffffffL) << 2));
        MemoryBlock tb = m.getBlock(t);
        if (tb != null && tb.isExecute() && tb.getName().endsWith(".text")) { currentProgram.getSymbolTable().addExternalEntryPoint(t); made++; }
      }
      println("MAPPED " + n + " at " + base + ", " + made + " calls");
    }
    Address s = toAddr(0x089cba90L);
    if (m.getBlock(s) == null) uninit(m, "boot.bss", s, 0x09a5f200L - 0x089cba90L);
  }
  void block(Memory m, String n, Address at, byte[] b, int from, int to, boolean x) throws Exception {
    MemoryBlock k = m.createInitializedBlock(n, at, new java.io.ByteArrayInputStream(b, from, to - from), to - from, monitor, false);
    k.setPermissions(true, !x, x);
  }
  void uninit(Memory m, String n, Address at, long len) throws Exception {
    m.createUninitializedBlock(n, at, len, false).setPermissions(true, true, false);
  }
}
