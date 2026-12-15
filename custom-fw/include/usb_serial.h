#ifndef USB_SERIAL_H
#define USB_SERIAL_H

#include <stdint.h>

void usb_serial_init(void);
void usb_serial_shutdown(void);
void usb_serial_poll(void);
int usb_serial_getc(void);
void usb_serial_putc(char c);
/* Bulk write to the USB CDC ring only (no USART mirror).  Used by the USB
 * scope mode for binary frames, which must never reach USART1. */
void usb_serial_write(const void *data, uint32_t len);
/* Drop anything still queued for the host (framing resync on mode change). */
void usb_serial_flush_tx(void);
int usb_serial_connected(void);

#endif /* USB_SERIAL_H */
