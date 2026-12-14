// Print code references to one or more addresses, with the containing function.
// @category DSO510

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;

public class RefsTo extends GhidraScript {
    @Override
    public void run() throws Exception {
        for (String arg : getScriptArgs()) {
            Address addr = toAddr(Long.decode(arg));
            println("");
            println("=== refs to " + addr + " ===");
            int n = 0;
            for (Reference r : getReferencesTo(addr)) {
                Address from = r.getFromAddress();
                Function f = getFunctionContaining(from);
                println(String.format("  %s %-14s in %s", from,
                        r.getReferenceType(),
                        f == null ? "(no function)" : (f.getName() + " @ " + f.getEntryPoint())));
                n++;
            }
            if (n == 0) {
                println("  (none)");
            }
        }
    }
}
