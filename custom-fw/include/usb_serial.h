#ifndef USB_SERIAL_H
#define USB_SERIAL_H

#include <stdint.h>

void usb_serial_init(void);
void usb_serial_shutdown(void);
void usb_serial_poll(void);
int usb_serial_getc(void);
void usb_serial_putc(char c);
/* Bulk write to the USB CDC ring only (no USART mirror).  Used by the USB
 * scope mode for binary frames, which must never reach USART1.  Callers that
 * must not tear a frame should reserve the whole frame first with
 * usb_serial_tx_space(). */
void usb_serial_write(const void *data, uint32_t len);
/* Free bytes in the TX ring.  The USB scope mode queues a whole frame only
 * when it fits; text output may be dropped when a stalled host fills the
 * ring (usb_serial_putc() never blocks the console for long). */
uint32_t usb_serial_tx_space(void);
/* Drop anything still queued for the host (framing resync on mode change). */
void usb_serial_flush_tx(void);
int usb_serial_connected(void);

#endif /* USB_SERIAL_H */
