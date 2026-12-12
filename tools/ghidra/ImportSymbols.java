// Apply names from src/dos/symbols*.txt to the program.
// args: <symbols dir> <load segment>   (load segment = Ghidra's image base paragraph, e.g. 0x1000)
// Locations: CS:off -> _TEXT (paragraph 0), DS:off -> DGROUP (paragraph 0x45DC),
// SEG_xxxx:off -> paragraph xxxx; all relative to the load segment.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.file.*;

public class ImportSymbols extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File dir = new File(args[0]);
        int load = Integer.decode(args[1]);
        AddressSpace space = currentProgram.getAddressFactory().getDefaultAddressSpace();
        int n = 0;
        File[] files = dir.listFiles((d, name) -> name.startsWith("symbols") && name.endsWith(".txt"));
        java.util.Arrays.sort(files);
        for (File f : files) {
            for (String line : Files.readAllLines(f.toPath())) {
                line = line.replaceAll("#.*", "").trim();
                if (line.isEmpty()) continue;
                String[] p = line.split("\\s+");
                String[] loc = p[1].split(":");
                int seg;
                if (loc[0].equals("CS")) seg = 0;
                else if (loc[0].equals("DS")) seg = 0x45DC;
                else seg = Integer.parseInt(loc[0].substring(4), 16);
                int off = Integer.parseInt(loc[1], 16);
                Address a = ((SegmentedAddressSpace) space).getAddress(load + seg, off);
                String name = p[0];
                if (p[2].equals("NEAR") || p[2].equals("FAR")) {
                    Function fn = getFunctionAt(a);
                    if (fn == null) fn = createFunction(a, name);
                    if (fn != null) fn.setName(name, SourceType.USER_DEFINED);
                } else {
                    createLabel(a, name, true, SourceType.USER_DEFINED);
                }
                n++;
            }
        }
        println("applied " + n + " symbols");
    }
}
