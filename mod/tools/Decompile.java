// Headless Ghidra script: decompile the function containing each address argument, with its callers.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.Reference;
public class Decompile extends GhidraScript {
  public void run() throws Exception {
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    for (String a : getScriptArgs()) {
      Address at = toAddr(a); Function f = getFunctionContaining(at);
      StringBuilder refs = new StringBuilder();
      for (Reference r : getReferencesTo(f == null ? at : f.getEntryPoint())) {
        Function c = getFunctionContaining(r.getFromAddress());
        refs.append(" ").append(r.getFromAddress()).append(c == null ? "" : "(" + c.getName() + ")");
      }
      println("@@ " + a + " " + (f == null ? "no function" : f.getName()) + " refs:" + refs);
      if (f != null) println(d.decompileFunction(f, 60, monitor).getDecompiledFunction().getC());
    }
  }
}
