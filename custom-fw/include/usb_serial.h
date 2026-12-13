#ifndef USB_SERIAL_H
#define USB_SERIAL_H

#include <stdint.h>

void usb_serial_init(void);
void usb_serial_shutdown(void);
void usb_serial_poll(void);
int usb_serial_getc(void);
void usb_serial_putc(char c);
int usb_serial_connected(void);

#endif /* USB_SERIAL_H */
