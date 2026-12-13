// Annotate the DSO-510 app vector table (image base 0x08007000).
// Run with:
//   ghidra-analyzeHeadless tools/ghidra/projects dso510 \
//     -process APP_DSO-510_V2.0.5_250114.bin -noanalysis \
//     -scriptPath "$PWD/tools/ghidra/scripts" -postScript AnnotateVectors.java
// @category DSO510

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.SourceType;

public class AnnotateVectors extends GhidraScript {
    private static final long IMAGE_BASE = 0x08007000L;
    private static final int VECTOR_BYTES = 0x184;

    private static final String[] SYSTEM = {
        "initial_sp", "Reset", "NMI", "HardFault", "MemManage", "BusFault",
        "UsageFault", "reserved7", "reserved8", "reserved9", "reserved10",
        "SVCall", "DebugMon", "reserved13", "PendSV", "SysTick"
    };

    private long readVector(Memory mem, long addr) throws Exception {
        return Integer.toUnsignedLong(mem.getInt(toAddr(addr)));
    }

    private void label(Address addr, String name) {
        try {
            createLabel(addr, name, true, SourceType.USER_DEFINED);
        } catch (Exception e) {
            println("label " + name + " failed: " + e.getMessage());
        }
    }

    private void handler(long vector, String name) {
        long target = vector & ~1L;
        Address addr = toAddr(target);
        try {
            Function f = getFunctionAt(addr);
            if (f == null) {
                disassemble(addr);
                f = createFunction(addr, name);
            }
            if (f != null) {
                f.setName(name, SourceType.USER_DEFINED);
            }
        } catch (Exception e) {
            println("handler " + name + " @ " + addr + " failed: " + e.getMessage());
        }
    }

    @Override
    public void run() throws Exception {
        Memory mem = currentProgram.getMemory();

        // System exception vectors.
        for (int i = 0; i < SYSTEM.length; i++) {
            Address vec = toAddr(IMAGE_BASE + i * 4L);
            long value = readVector(mem, IMAGE_BASE + i * 4L);
            label(vec, "vector_" + SYSTEM[i]);
            setPlateComment(vec, String.format("vector[%d] %s = 0x%08x", i, SYSTEM[i], value));
            if (i != 0 && value != 0) {
                handler(value, "handler_" + SYSTEM[i]);
            }
        }

        // IRQ vectors: 81 entries, starting at offset 0x40.
        int irqCount = (VECTOR_BYTES / 4) - SYSTEM.length;
        long defaultValue = readVector(mem, IMAGE_BASE + 0x40);
        for (int i = 0; i < irqCount; i++) {
            long vecAddr = IMAGE_BASE + 0x40 + i * 4L;
            long value = readVector(mem, vecAddr);
            Address vec = toAddr(vecAddr);
            label(vec, String.format("vector_IRQ%02d", i));
            setPlateComment(vec, String.format("IRQ[%d] = 0x%08x", i, value));
            if (value != 0 && value != defaultValue) {
                handler(value, String.format("IRQ%02d_handler", i));
            }
        }

        handler(defaultValue, "Default_IRQ_Handler");
        println("Annotated " + (SYSTEM.length + irqCount) + " vectors at base 0x" +
                Long.toHexString(IMAGE_BASE));
    }
}
