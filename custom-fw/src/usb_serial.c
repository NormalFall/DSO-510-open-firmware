/*
 * USB CDC-ACM console for the DSO-510.
 *
 * The stock bootloader leaves the USB 48 MHz HICK clock selected; this file
 * selects it explicitly, initialises the AT32 USB device stack with the CDC
 * ACM class, and exposes a small ring-buffered byte stream.  The main console
 * in dso510.c writes to both USART1 and this port.
 */

#include "usb_serial.h"

#include <stdint.h>

/* Keep the USB translation unit on the vendor header only; the rest of the
 * firmware uses the small DSO-510 register map. */
extern void delay_ms(uint32_t ms);
extern uint32_t millis(void);

#define USB_CRM_MISC1   (*(volatile uint32_t *)0x40021030u)
#define USB_CRM_MISC3   (*(volatile uint32_t *)0x40021054u)
#define USB_CRM_APB1EN  (*(volatile uint32_t *)0x4002101Cu)
#define USB_CRM_APB1RST (*(volatile uint32_t *)0x40021010u)
#define USB_CRM_APB2EN  (*(volatile uint32_t *)0x40021018u)
#define USB_NVIC_ISER0  (*(volatile uint32_t *)0xE000E100u)
#define USB_NVIC_ICER0  (*(volatile uint32_t *)0xE000E180u)
#define USB_NVIC_ICPR0  (*(volatile uint32_t *)0xE000E280u)
#define USB_NVIC_IPR20  (*(volatile uint8_t  *)0xE000E414u) /* IRQ 20 */

#define USB_ACC_CTRL1   (*(volatile uint32_t *)0x40015804u)
#define USB_ACC_C1      (*(volatile uint32_t *)0x4001580Cu)
#define USB_ACC_C2      (*(volatile uint32_t *)0x40015810u)
#define USB_ACC_C3      (*(volatile uint32_t *)0x40015814u)

#include "usbd_core.h"
#include "usbd_int.h"
#include "cdc_class.h"
#include "cdc_desc.h"

#define USB_RX_RING_SIZE 256u
#define USB_TX_RING_SIZE 8192u
/* A host that closed the port leaves the CDC device *configured*, so the bulk
 * IN endpoint simply stops completing.  Never let that stall the console: after
 * this long without the ring draining, text output is dropped (see
 * usb_serial_putc()). */
#define USB_TX_STALL_MS 1000u

usbd_core_type usb_core_dev;

static uint8_t rx_ring[USB_RX_RING_SIZE];
static volatile uint16_t rx_head;
static volatile uint16_t rx_tail;

static uint8_t tx_ring[USB_TX_RING_SIZE];
static volatile uint16_t tx_head;
static volatile uint16_t tx_tail;
/* millis() of the first byte that could not be queued, 0 while the ring has
 * room.  Only the console task touches it (like tx_head/tx_tail). */
static uint32_t tx_stall_ms;

static int usb_started;

void usb_delay_ms(uint32_t ms)
{
  delay_ms(ms);
}

void usb_delay_us(uint32_t us)
{
  while (us--) {
    __asm volatile("nop");
  }
}

static void usb_clock_init(void)
{
  /* 48 MHz HICK to USB and to the USB serial interface engine.  The HICK
   * trim values match the stock firmware's usb_clock48m_select(). */
  USB_CRM_APB2EN |= (1u << 22);             /* ACC clock */
  USB_ACC_C1 = 7980;
  USB_ACC_C2 = 8000;
  USB_ACC_C3 = 8020;
  USB_ACC_CTRL1 |= 0x3u;                    /* entrim | calon */

  USB_CRM_MISC1 |= (1u << 25);              /* hickdiv = 0 -> 48 MHz HICK */
  USB_CRM_MISC3 |= (1u << 8) | (1u << 9);   /* hick_to_usb, hick_to_sclk */
  delay_ms(50);                             /* let the ACC/HICK settle */

  USB_CRM_APB1EN |= (1u << 23);             /* USB peripheral clock */
  USB_CRM_APB1RST |= (1u << 23);
  delay_ms(10);
  USB_CRM_APB1RST &= ~(1u << 23);
  delay_ms(10);
}

static int rx_put(uint8_t c)
{
  uint16_t next = (uint16_t)((rx_head + 1u) % USB_RX_RING_SIZE);
  if (next == rx_tail) {
    return -1;
  }
  rx_ring[rx_head] = c;
  rx_head = next;
  return 0;
}

static int tx_put(uint8_t c)
{
  uint16_t next = (uint16_t)((tx_head + 1u) % USB_TX_RING_SIZE);
  if (next == tx_tail) {
    return -1;
  }
  tx_ring[tx_head] = c;
  tx_head = next;
  return 0;
}

/* Free bytes in the TX ring (one slot is kept empty to tell full from empty).
 * Used by the USB scope mode to queue a whole frame or none of it. */
static uint16_t tx_space(void)
{
  uint16_t head = tx_head;
  uint16_t tail = tx_tail;
  if (head >= tail) {
    return (uint16_t)(USB_TX_RING_SIZE - 1u - (head - tail));
  }
  return (uint16_t)(tail - head - 1u);
}

void usb_serial_init(void)
{
  usb_clock_init();

  /* USBFS_L_CAN1_RX0 is IRQ 20 -> NVIC ISER0 bit 20.  Keep it masked while
   * the core is initialised, then force a clean disconnect/connect so the
   * host sees a new device after a soft reset. */
  USB_NVIC_ICER0 = (1u << 20);
  USB_NVIC_ICPR0 = (1u << 20);

  /* Priority 6: numerically below configMAX_SYSCALL_INTERRUPT_PRIORITY (5),
   * so the handler is masked by FreeRTOS critical sections.  It only pushes
   * bytes into the CDC rings and never calls a kernel API. */
  USB_NVIC_IPR20 = (uint8_t)(6u << 4);

  usbd_core_init(&usb_core_dev, USB, &cdc_class_handler, &cdc_desc_handler, 0);
  usbd_disconnect(&usb_core_dev);
  delay_ms(100);
  usbd_connect(&usb_core_dev);
  USB_NVIC_ISER0 = (1u << 20);
  usb_started = 1;
}

void usb_serial_shutdown(void)
{
  if (!usb_started) {
    return;
  }
  /* Drop the D+ pull-up so the host sees a disconnect before the MCU reset.
   * Without this the host can keep the old CDC device state and miss the
   * bootloader's mass-storage device. */
  usbd_disconnect(&usb_core_dev);
  USB_NVIC_ICER0 = (1u << 20);
  USB_NVIC_ICPR0 = (1u << 20);
  delay_ms(150);
  usb_started = 0;
}

void usb_serial_poll(void)
{
  uint8_t packet[64];
  /* Set when the last flushed packet filled the bulk IN endpoint exactly. */
  static int tx_need_zlp;

  if (!usb_started) {
    return;
  }

  /* Drain received CDC packets into the console ring. */
  uint16_t n;
  while ((n = usb_vcp_get_rxdata(&usb_core_dev, packet)) > 0u) {
    for (uint16_t i = 0; i < n; i++) {
      (void)rx_put(packet[i]);
    }
  }

  if (usb_core_dev.conn_state != USB_CONN_STATE_CONFIGURED) {
    tx_need_zlp = 0;
    tx_stall_ms = 0u;
    return;
  }

  /* Flush queued console bytes in <=64-byte bulk transfers.  A transfer whose
   * last packet is exactly the endpoint maximum size has to be terminated with
   * a zero-length packet: without it the host keeps the transfer open until
   * the next write starts, so a reply that happens to be a multiple of 64
   * bytes would only show up after the next command. */
  for (;;) {
    uint16_t head = tx_head;
    uint16_t tail = tx_tail;
    if (head == tail) {
      if (tx_need_zlp &&
          usb_vcp_send_data(&usb_core_dev, tx_ring, 0u) == SUCCESS) {
        tx_need_zlp = 0;
      }
      /* The drain caught up: output is flowing again, so usb_serial_putc()
       * may wait a little for the next full-ring case. */
      tx_stall_ms = 0u;
      break;
    }

    uint16_t chunk = (head > tail) ? (uint16_t)(head - tail)
                                   : (uint16_t)(USB_TX_RING_SIZE - tail);
    if (chunk > 64u) {
      chunk = 64u;
    }

    if (usb_vcp_send_data(&usb_core_dev, &tx_ring[tail], chunk) != SUCCESS) {
      break;
    }
    tx_tail = (uint16_t)((tail + chunk) % USB_TX_RING_SIZE);
    tx_need_zlp = (chunk == 64u);
  }
}

int usb_serial_getc(void)
{
  if (rx_head == rx_tail) {
    return -1;
  }
  int c = rx_ring[rx_tail];
  rx_tail = (uint16_t)((rx_tail + 1u) % USB_RX_RING_SIZE);
  return c;
}

void usb_serial_write(const void *data, uint32_t len)
{
  const uint8_t *p = (const uint8_t *)data;
  for (uint32_t i = 0; i < len; i++) {
    usb_serial_putc((char)p[i]);
  }
}

void usb_serial_flush_tx(void)
{
  /* Only safe while no transfer is in flight: the USB scope mode calls this
   * from the console task before the first frame, after the host command. */
  tx_tail = tx_head;
  tx_stall_ms = 0u;
}

uint32_t usb_serial_tx_space(void)
{
  return usb_started ? (uint32_t)tx_space() : 0u;
}

void usb_serial_putc(char c)
{
  if (!usb_started) {
    return;
  }

  if (tx_put((uint8_t)c) == 0) {
    tx_stall_ms = 0u;
    return;
  }

  /* The ring is full.  A host that closed the port leaves the CDC device
   * configured, so the endpoint can stay busy forever; blocking here would
   * stop the console task from consuming key events (input appears dead while
   * the GUI keeps redrawing).  Give the host a short chance to drain, then
   * drop output until the ring moves again.  Bulk users (USB frames, `shot`)
   * either check usb_serial_tx_space() first or accept a truncated stream. */
  if (!usb_serial_connected()) {
    return;
  }

  usb_serial_poll();
  if (tx_put((uint8_t)c) == 0) {
    tx_stall_ms = 0u;
    return;
  }

  uint32_t now = millis();
  if (tx_stall_ms == 0u) {
    tx_stall_ms = now != 0u ? now : 1u;
  }
  if ((uint32_t)(now - tx_stall_ms) >= USB_TX_STALL_MS) {
    return; /* stalled host: drop instead of blocking */
  }

  delay_ms(1);
  usb_serial_poll();
  if (tx_put((uint8_t)c) == 0) {
    tx_stall_ms = 0u;
  }
}

int usb_serial_connected(void)
{
  return usb_started &&
         usb_core_dev.conn_state == USB_CONN_STATE_CONFIGURED;
}

void USBFS_L_CAN1_RX0_IRQHandler(void)
{
  usbd_irq_handler(&usb_core_dev);
}
