// Decompile the function that contains each given address (no creation).
// @category DSO510

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;

public class DecompileContaining extends GhidraScript {
    @Override
    public void run() throws Exception {
        DecompInterface decomp = new DecompInterface();
        decomp.toggleCCode(true);
        decomp.toggleSyntaxTree(true);
        if (!decomp.openProgram(currentProgram)) {
            println("failed to open program in decompiler");
            return;
        }

        for (String arg : getScriptArgs()) {
            Address addr = toAddr(Long.decode(arg));
            Function f = getFunctionContaining(addr);
            if (f == null) {
                println("no function containing " + arg);
                continue;
            }
            DecompileResults res = decomp.decompileFunction(f, 120, monitor);
            if (!res.decompileCompleted()) {
                println("decompile failed for " + f.getName() + " @ " + f.getEntryPoint());
                continue;
            }
            println("");
            println("/* ===== " + f.getName() + " @ " + f.getEntryPoint() +
                    " size=" + f.getBody().getNumAddresses() + " (for " + arg + ") ===== */");
            println(res.getDecompiledFunction().getC());
        }
    }
}
