# FreeRTOS-Kernel (vendored)

FreeRTOS-Kernel **11.1.0**, imported unmodified from
<https://github.com/FreeRTOS/FreeRTOS-Kernel> (tag `V11.1.0`).

Only what the DSO-510 build needs is vendored:

```text
tasks.c queue.c list.c event_groups.c stream_buffer.c timers.c
include/                              kernel headers (FreeRTOS.h, task.h, ...)
portable/ARM_CM4F/port.c              Cortex-M4F GCC port
portable/ARM_CM4F/portmacro.h
portable/MemMang/heap_4.c             first-fit heap with coalescing
LICENSE.md                            MIT
```

`timers.c` is present but not linked: the firmware sets `configUSE_TIMERS 0`.
Everything else (`croutine.c`, other ports, CMake files, demos) was left out.

Project-specific configuration is in `include/FreeRTOSConfig.h`
(240 MHz, 1 kHz tick, 16 KiB heap, 4 NVIC priority bits).  The kernel-owned
exception handlers are mapped onto the startup vector table there:

```c
#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler
```

`SysTick_Handler()` lives in `src/rtos_time.c` and forwards to
`xPortSysTickHandler()` once the scheduler is running.

To update, re-copy the same file set from a newer upstream tag and rebuild.
