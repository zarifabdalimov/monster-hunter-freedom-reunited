import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
public class Summary extends GhidraScript {
  public void run() throws Exception {
    println("LANG " + currentProgram.getLanguageID() + " BASE " + currentProgram.getImageBase());
    for (MemoryBlock b : currentProgram.getMemory().getBlocks()) println("BLOCK " + b.getName() + " " + b.getStart() + "-" + b.getEnd() + " x=" + b.isExecute());
    int n=0, named=0; for (Function f : currentProgram.getFunctionManager().getFunctions(true)) { n++; if (!f.getName().startsWith("FUN_")) named++; }
    println("FUNCS " + n + " NAMED " + named + " INSNS " + currentProgram.getListing().getNumInstructions());
  }
}
