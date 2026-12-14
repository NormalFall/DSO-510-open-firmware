// Print disassembly for an address range.
// @category DSO510

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Instruction;

public class DumpCode extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        Address start = toAddr(Long.decode(a[0]));
        Address end = toAddr(Long.decode(a[1]));
        Instruction ins = getInstructionAt(start);
        while (ins != null && ins.getAddress().compareTo(end) <= 0) {
            println(ins.getAddress() + ":  " + ins.toString());
            ins = ins.getNext();
        }
    }
}
