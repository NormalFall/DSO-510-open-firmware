/* Minimal AT32F403A configuration for the standalone USB stack.
 * Only the USB driver needs the device header; the rest of the DSO-510
 * custom firmware uses its own small register definitions. */
#ifndef __AT32F403A_407_CONF_H
#define __AT32F403A_407_CONF_H

#define USB_MODULE_ENABLED

#include "at32f403a_407_crm.h"
#include "at32f403a_407_usb.h"

#endif
