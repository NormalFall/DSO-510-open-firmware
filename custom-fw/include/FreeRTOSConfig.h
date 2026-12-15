/*
 * FreeRTOS configuration for the DSO-510 custom firmware.
 *
 * Target: AT32F403AVGT7, Cortex-M4F, 240 MHz, 4 implemented NVIC priority
 * bits, 224 KiB SRAM of which ~157 KiB is the GUI framebuffer + state.
 *
 * The kernel is vendored in third_party/freertos (see THIRD_PARTY.md).
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ------------------------------------------------------------------ */
/* Scheduler                                                          */
/* ------------------------------------------------------------------ */
#define configUSE_PREEMPTION                       1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION    1
#define configUSE_TICKLESS_IDLE                    0
#define configCPU_CLOCK_HZ                         (240000000UL)
#define configTICK_RATE_HZ                         ((TickType_t)1000)
#define configMAX_PRIORITIES                       8
#define configMINIMAL_STACK_SIZE                   ((uint16_t)192)
#define configMAX_TASK_NAME_LEN                    12
#define configUSE_16_BIT_TICKS                     0
#define configIDLE_SHOULD_YIELD                    1
#define configUSE_TIME_SLICING                     1
#define configUSE_MINI_LIST_ITEM                   0

/* ------------------------------------------------------------------ */
/* Synchronisation / IPC                                              */
/* ------------------------------------------------------------------ */
#define configUSE_MUTEXES                          1
#define configUSE_RECURSIVE_MUTEXES                0
#define configUSE_COUNTING_SEMAPHORES              0
#define configUSE_QUEUE_SETS                       0
#define configUSE_TASK_NOTIFICATIONS               1
#define configQUEUE_REGISTRY_SIZE                  0

/* ------------------------------------------------------------------ */
/* Memory: heap_4 pool, all tasks/queues come from it                  */
/* ------------------------------------------------------------------ */
#define configSUPPORT_STATIC_ALLOCATION            0
#define configSUPPORT_DYNAMIC_ALLOCATION           1
#define configTOTAL_HEAP_SIZE                      ((size_t)(16 * 1024))
#define configAPPLICATION_ALLOCATED_HEAP           0

/* ------------------------------------------------------------------ */
/* Optional kernel features                                           */
/* ------------------------------------------------------------------ */
#define configUSE_TIMERS                           0
#define configUSE_CO_ROUTINES                      0
#define configUSE_TRACE_FACILITY                   1
#define configUSE_STATS_FORMATTING_FUNCTIONS       1
#define configUSE_NEWLIB_REENTRANT                 0
#define configENABLE_BACKWARD_COMPATIBILITY        0
#define configNUM_TASK_LOCAL_STORAGE_POINTERS      0
#define configCHECK_HANDLER_INSTALLATION           1

/* ------------------------------------------------------------------ */
/* Hooks                                                              */
/* ------------------------------------------------------------------ */
#define configUSE_IDLE_HOOK                        1
#define configUSE_TICK_HOOK                        0
#define configUSE_MALLOC_FAILED_HOOK               1
#define configCHECK_FOR_STACK_OVERFLOW             2
#define configUSE_DAEMON_TASK_STARTUP_HOOK         0

/* ------------------------------------------------------------------ */
/* Runtime stats                                                      */
/* ------------------------------------------------------------------ */
#define configGENERATE_RUN_TIME_STATS              0

/* ------------------------------------------------------------------ */
/* Interrupt priorities (4 implemented bits -> shift of 4)            */
/* ------------------------------------------------------------------ */
#define configPRIO_BITS                            4

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY    15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5

#define configKERNEL_INTERRUPT_PRIORITY \
  (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
  (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ------------------------------------------------------------------ */
/* Assertions: print file/line on the console and halt                */
/* ------------------------------------------------------------------ */
extern void dso510_rtos_assert_failed(const char *file, int line);

#define configASSERT(x)                                        \
  do {                                                         \
    if ((x) == 0) {                                            \
      dso510_rtos_assert_failed(__FILE__, __LINE__);           \
    }                                                          \
  } while (0)

/* ------------------------------------------------------------------ */
/* Map the kernel exception handlers onto the startup vector table    */
/* ------------------------------------------------------------------ */
#define vPortSVCHandler                            SVC_Handler
#define xPortPendSVHandler                         PendSV_Handler

/* FreeRTOS.h needs these even with the corresponding features disabled. */
#define INCLUDE_vTaskPrioritySet                   1
#define INCLUDE_uxTaskPriorityGet                  1
#define INCLUDE_vTaskDelete                        1
#define INCLUDE_vTaskSuspend                       1
#define INCLUDE_xTaskDelayUntil                    1
#define INCLUDE_vTaskDelay                         1
#define INCLUDE_xTaskGetSchedulerState             1
#define INCLUDE_xTaskGetCurrentTaskHandle          1
#define INCLUDE_uxTaskGetStackHighWaterMark        1
#define INCLUDE_xTaskGetIdleTaskHandle             1
#define INCLUDE_xTaskGetHandle                     1
#define INCLUDE_xTaskAbortDelay                     1

#endif /* FREERTOS_CONFIG_H */
