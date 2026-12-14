/*
 * Startup for the DSO-510 custom firmware.
 *
 * The application is linked at 0x08007000 and is entered by the vendor IAP
 * bootloader.  The bootloader leaves the XMC/LCD pin muxing in place, so this
 * image only has to set VTOR, initialise C data, and run.
 */

#include <stdint.h>

extern uint32_t _estack;

extern int main(void);
extern void SysTick_Handler(void);
extern void SVC_Handler(void);
extern void PendSV_Handler(void);
extern void USART1_IRQHandler(void);
extern void USBFS_L_CAN1_RX0_IRQHandler(void);
extern void EXINT2_Handler(void);
extern void Reset_Handler(void);

void Default_Handler(void)
{
  while (1) {
    __asm volatile("nop");
  }
}

__attribute__((section(".vectors"), used)) const void *vector_table[97] = {
    (void *)&_estack, Reset_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, SVC_Handler,
    Default_Handler, Default_Handler, PendSV_Handler, SysTick_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    EXINT2_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    USBFS_L_CAN1_RX0_IRQHandler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, USART1_IRQHandler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler,
};
