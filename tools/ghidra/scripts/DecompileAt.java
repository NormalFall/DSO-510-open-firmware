// Decompile one or more functions by entry address.
// Example:
//   ghidra-analyzeHeadless tools/ghidra/projects dso510 \
//     -process APP_DSO-510_V2.0.5_250114.bin -noanalysis \
//     -scriptPath "$PWD/tools/ghidra/scripts" \
//     -postScript DecompileAt.java 0x080290f8 0x080072d0
// @category DSO510

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompileAt extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length == 0) {
            println("usage: DecompileAt.java <addr> [addr...]");
            return;
        }

        DecompInterface decomp = new DecompInterface();
        decomp.toggleCCode(true);
        decomp.toggleSyntaxTree(true);
        if (!decomp.openProgram(currentProgram)) {
            println("failed to open program in decompiler");
            return;
        }

        for (String arg : args) {
            Address addr = toAddr(Long.decode(arg));
            Function f = getFunctionAt(addr);
            if (f == null) {
                // Try to create it if Ghidra missed it.
                try {
                    disassemble(addr);
                    f = createFunction(addr, null);
                } catch (Exception e) {
                    println("no function at " + arg + ": " + e.getMessage());
                    continue;
                }
            }
            if (f == null) {
                println("no function at " + arg);
                continue;
            }

            DecompileResults res = decomp.decompileFunction(f, 120, monitor);
            if (!res.decompileCompleted()) {
                println("decompile failed for " + f.getName() + " @ " + f.getEntryPoint());
                continue;
            }

            println("");
            println("/* ===== " + f.getName() + " @ " + f.getEntryPoint() +
                    " size=" + f.getBody().getNumAddresses() + " ===== */");
            println(res.getDecompiledFunction().getC());
        }

        decomp.dispose();
    }
}
