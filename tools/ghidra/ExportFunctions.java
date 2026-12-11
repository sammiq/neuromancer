// Export function list (+ optional decompilation) for the analysed program.
// args: <outdir>
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;

public class ExportFunctions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String out = getScriptArgs()[0];
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        try (PrintWriter fl = new PrintWriter(new FileWriter(out + "/functions.tsv"));
             PrintWriter dc = new PrintWriter(new FileWriter(out + "/decomp.c"))) {
            fl.println("addr\tsize\tname");
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                AddressSetView body = f.getBody();
                fl.println(f.getEntryPoint() + "\t" + body.getNumAddresses() + "\t" + f.getName());
                DecompileResults r = di.decompileFunction(f, 60, monitor);
                if (r != null && r.decompileCompleted())
                    dc.println("/* " + f.getEntryPoint() + " */\n" + r.getDecompiledFunction().getC());
            }
        }
    }
}
