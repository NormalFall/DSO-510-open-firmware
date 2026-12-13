// Apply the FreeRTOS/DSO-510 names recovered from the firmware.
// @category DSO510

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class NameSymbols extends GhidraScript {
    private void fn(long addr, String name) {
        Address a = toAddr(addr);
        try {
            Function f = getFunctionAt(a);
            if (f == null) {
                disassemble(a);
                f = createFunction(a, name);
            }
            if (f != null) {
                f.setName(name, SourceType.USER_DEFINED);
            }
        } catch (Exception e) {
            println("fn " + name + " @ " + a + " failed: " + e.getMessage());
        }
    }

    private void label(long addr, String name) {
        try {
            createLabel(toAddr(addr), name, true, SourceType.USER_DEFINED);
        } catch (Exception e) {
            println("label " + name + " @ " + toAddr(addr) + " failed: " + e.getMessage());
        }
    }

    private void comment(long addr, String text) {
        try {
            setPlateComment(toAddr(addr), text);
        } catch (Exception e) {
            println("comment @ " + toAddr(addr) + " failed: " + e.getMessage());
        }
    }

    @Override
    public void run() throws Exception {
        // Entry / C runtime.
        fn(0x080072f0L, "Reset_Handler");
        fn(0x08007184L, "__main");
        fn(0x0801c6a0L, "SystemInit");
        fn(0x08022c64L, "low_level_init");
        fn(0x080290f8L, "main");
        comment(0x080290f8L,
            "Likely main(): clocks, DMA/ADC/USB/UI init, then creates FreeRTOS objects.\n" +
            "Tasks: display (prio 2, 512 words), key (prio 4, 128 words), osc (prio 1, 320 words).\n" +
            "Timers: Timer1 10 ms key scan/housekeeping, Timer2 1000 ms periodic.");

        // FreeRTOS kernel API.
        fn(0x0802fb0cL, "xQueueCreate");
        fn(0x0802fc1cL, "xQueueGenericSend");
        fn(0x08030180L, "xQueueReceive");
        fn(0x08030e04L, "xTaskCreate");
        fn(0x080316a8L, "xTimerCreate");
        fn(0x0802cfe4L, "pvPortMalloc");
        fn(0x0802f990L, "vPortFree");
        fn(0x0802bba0L, "app_malloc");

        // Application tasks and timer callbacks.
        fn(0x0802db54L, "task_display");
        fn(0x0802dc28L, "task_key");
        fn(0x0802dce0L, "task_osc");
        fn(0x0802ef00L, "timer1_cb_10ms");
        fn(0x0802f16cL, "timer2_cb_1s");

        // Helpers.
        fn(0x08025fa8L, "GPIO_Init");
        fn(0x08008264L, "memset");
        fn(0x0801b218L, "shutdown_or_poweroff");
        fn(0x0802f1ccL, "usb_ep_config");

        // Exception / IRQ handlers (AT32F403A names).
        fn(0x0800b6d8L, "HardFault_Handler");
        fn(0x08007324L, "Default_Handler");
        fn(0x0801c670L, "SysTick_Handler");
        fn(0x08009360L, "EXINT0_IRQHandler");
        fn(0x08008f70L, "DMA1_Channel2_IRQHandler");
        fn(0x080091d0L, "DMA1_Channel5_IRQHandler");
        fn(0x08009204L, "DMA1_Channel7_IRQHandler");
        fn(0x0801c8b0L, "USBFS_L_CAN1_RX0_IRQHandler");
        fn(0x0801c728L, "TMR3_GLOBAL_IRQHandler");
        fn(0x0801c84cL, "TMR8_BRK_TMR12_IRQHandler");
        fn(0x0801c888L, "TMR8_OVF_TMR13_IRQHandler");

        // Key handler table: key codes are 1-based; table starts at 0x0802dca8.
        long[] keyHandlers = {
            0x0800acdcL, 0x0800af00L, 0x0800b0f8L, 0x08009fc0L, 0x0800aba0L,
            0x08009788L, 0x0800ace4L, 0x08009984L, 0x0800a688L, 0x0800ab64L,
            0x0800ab68L, 0x0800aadcL, 0x0800a8f4L, 0x0800aa48L
        };
        for (int i = 0; i < keyHandlers.length; i++) {
            fn(keyHandlers[i], String.format("key_handler_%02d", i + 1));
        }
        label(0x0802dca8L, "key_handler_table");
        comment(0x0802dca8L, "14 entries, key code 1..14; task_key indexes it as table[key-1].");

        // Display message handler table: 30 entries at 0x08034bd0.
        long[] displayHandlers = {
            0x0800b6dcL, 0x0800b840L, 0x0800bc8cL, 0x0800c07cL, 0x0800c930L,
            0x0800cfa4L, 0x0800d1b0L, 0x0800d2d8L, 0x0800d5d8L, 0x0800d698L,
            0x0800b894L, 0x0800b95cL, 0x0800b9b8L, 0x0800baf0L, 0x0800bb34L,
            0x0800bb78L, 0x0800bbd4L, 0x0800bc30L, 0x0800da90L, 0x0800da90L,
            0x0800da90L, 0x0800bd14L, 0x0800bd70L, 0x0800be44L, 0x0800bf2cL,
            0x0800bf94L, 0x0800da90L, 0x0800da90L, 0x0800da90L, 0x0800da90L
        };
        fn(0x0800da90L, "display_noop");
        for (int i = 0; i < displayHandlers.length; i++) {
            long a = displayHandlers[i];
            if (a != 0x0800da90L) {
                fn(a, String.format("display_handler_%02d", i));
            }
        }
        label(0x08034bd0L, "display_handler_table");
        comment(0x08034bd0L, "30 entries; task_display dispatches queue message ID 0..29 here.");

        // Key scan tables used by timer1_cb_10ms.
        label(0x080349e4L, "key_scan_codes");
        label(0x080349f8L, "key_scan_ports");
        label(0x08034a1cL, "key_scan_masks");

        // FreeRTOS object handles (RAM).
        label(0x20001eccL, "queue_display_events");
        label(0x20001ed0L, "queue_key_events");
        label(0x20001ed4L, "sem_display");
        label(0x20001ed8L, "sem_aux");
        label(0x20001edcL, "timer1_handle");
        label(0x20001ee0L, "timer2_handle");
        label(0x20001ee4L, "task_display_handle");
        label(0x20001ee8L, "task_key_handle");
        label(0x20001eecL, "task_osc_handle");

        // Async object names.
        label(0x0802b648L, "str_Timer1");
        label(0x0802b650L, "str_Timer2");
        label(0x0802b658L, "str_display");
        label(0x0804b5beL, "str_key");
        label(0x0804ab11L, "str_osc");

        println("DSO-510 symbol naming complete");
    }
}
