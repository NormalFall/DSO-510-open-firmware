/*
 * Time base and kernel glue for the RTOS build.
 *
 * FreeRTOS owns SysTick once vTaskStartScheduler() runs.  The board bring-up
 * done before that point (clock tree, USB enumeration delays, LCD reset) still
 * needs millisecond delays, so systick_init() programs SysTick at 1 kHz the
 * same way the bare-metal build did and SysTick_Handler() forwards to the
 * kernel only after the scheduler is running.  millis() therefore stays
 * monotonic across the hand-over and the rest of the firmware keeps using the
 * exact same API as before.
 */

#include "FreeRTOS.h"
#include "task.h"

#include "dso510.h"
#include "regs.h"

#define SYSTEM_CLOCK_HZ 240000000u

void xPortSysTickHandler(void);

static volatile uint32_t g_ms;
static volatile int g_systick_ready;

/* ------------------------------------------------------------------ */
/* SysTick                                                            */
/* ------------------------------------------------------------------ */
void SysTick_Handler(void)
{
  g_ms++;

  /* Before the scheduler starts there is no tick to account for; afterwards
   * the kernel must see every tick so timeouts and vTaskDelay() work. */
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    xPortSysTickHandler();
  }
}

void systick_init(void)
{
  /* The bootloader may have left peripheral IRQs enabled.  Mask everything in
   * the NVIC first; the drivers enable the lines they actually use. */
  for (int i = 0; i < 8; i++) {
    ((volatile uint32_t *)0xE000E180u)[i] = 0xFFFFFFFFu;
    ((volatile uint32_t *)0xE000E280u)[i] = 0xFFFFFFFFu;
  }

  SYST_RVR = (SYSTEM_CLOCK_HZ / 1000u) - 1u;
  SYST_CVR = 0;
  SYST_CSR = 7u; /* processor clock, interrupt, enable */

  /* Reset the two pieces of interrupt state that a *warm* start inherits.
   * The in-app updater jumps straight into reset.S, so nothing here is
   * cleared by a chip reset:
   *
   *   - SysTick's NVIC priority is still 0xFF from the previous image's
   *     xPortStartScheduler().  FreeRTOS only zeroes uxCriticalNesting in
   *     xPortStartScheduler() as well, so the *first* critical section used
   *     before the scheduler starts (xSemaphoreCreateMutex() in
   *     battery_init()) raises BASEPRI and never lowers it again.  With
   *     SysTick at 0xFF that masks the millisecond tick for the rest of the
   *     bring-up and every delay_ms() then spins forever on a frozen millis().
   *     Priority 0 cannot be masked by BASEPRI, so the tick keeps running
   *     like it does on a cold boot.
   *   - BASEPRI may be left raised by whatever code we were jumped from. */
  *(volatile uint32_t *)0xE000ED20u &= 0x00FFFFFFu; /* SHPR3: SysTick prio 0 */
  __asm volatile("msr basepri, %0" : : "r"(0) : "memory");

  g_systick_ready = 1;
  __asm volatile("cpsie i");
}

uint32_t millis(void)
{
  return g_ms;
}

/* ------------------------------------------------------------------ */
/* Delay                                                              */
/* ------------------------------------------------------------------ */
void delay_ms(uint32_t ms)
{
  /* Task context after the scheduler started: block properly so lower
   * priority tasks (GUI, key scan) keep running. */
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    TickType_t ticks = pdMS_TO_TICKS(ms);
    vTaskDelay(ticks ? ticks : 1u);
    return;
  }

  /* Bring-up phase: SysTick is already running at 1 kHz. */
  if (g_systick_ready) {
    uint32_t start = g_ms;
    while ((g_ms - start) < ms) {
      __asm volatile("nop");
    }
    return;
  }

  /* Last resort before SysTick exists (should not happen on this board). */
  while (ms--) {
    for (volatile uint32_t i = 0; i < 30000u; i++) {
      __asm volatile("nop");
    }
  }
}

/* ------------------------------------------------------------------ */
/* Kernel error hooks                                                 */
/* ------------------------------------------------------------------ */
void dso510_rtos_assert_failed(const char *file, int line)
{
  portDISABLE_INTERRUPTS();
  uart_printf("\r\nRTOS ASSERT %s:%d\r\n", file, line);
  for (;;) {
    __asm volatile("nop");
  }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name)
{
  portDISABLE_INTERRUPTS();
  (void)task;
  uart_printf("\r\nRTOS STACK OVERFLOW in '%s'\r\n", name);
  for (;;) {
    __asm volatile("nop");
  }
}

void vApplicationMallocFailedHook(void)
{
  portDISABLE_INTERRUPTS();
  uart_puts("\r\nRTOS MALLOC FAILED (configTOTAL_HEAP_SIZE)\r\n");
  for (;;) {
    __asm volatile("nop");
  }
}

void vApplicationIdleHook(void)
{
  /* Nothing to do; sleep until the next interrupt (tick or USB). */
  __asm volatile("wfi");
}
