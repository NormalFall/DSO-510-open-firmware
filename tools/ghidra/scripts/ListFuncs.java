// List functions in address order.
// @category DSO510

import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;

public class ListFuncs extends GhidraScript {
    @Override
    public void run() throws Exception {
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        int n = 0;
        while (it.hasNext() && !monitor.isCancelled()) {
            Function f = it.next();
            println(String.format("%s  %6d  %s",
                    f.getEntryPoint(),
                    f.getBody().getNumAddresses(),
                    f.getName()));
            n++;
        }
        println("total functions: " + n);
    }
}
