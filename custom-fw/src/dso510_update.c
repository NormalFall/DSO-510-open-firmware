/*
 * In-application firmware updater.
 *
 * The new image is received over the USB CDC console, staged in the W25Q64
 * external flash at 0x400000, then copied into the internal application
 * region 0x08007000..0x0804C480 by a RAM-resident routine.  The vendor
 * bootloader and the settings page are never touched.
 */

#include "dso510.h"
#include "dso510_update.h"
#include "usb_serial.h"

#include <string.h>

#define W25Q_SECTOR_SIZE 4096u
#define W25Q_PAGE_SIZE   256u

static int g_update_active;
static uint32_t g_update_len;
static uint32_t g_update_expected_crc;
static uint32_t g_update_crc;
static uint32_t g_update_received;
static uint32_t g_update_addr;
static uint8_t g_update_page[W25Q_PAGE_SIZE];
static uint32_t g_update_page_len;

void dso510_update_apply(uint32_t stage, uint32_t length);

/* ------------------------------------------------------------------ */
/* W25Q64 helpers (flash-resident, used during receive)               */
/* ------------------------------------------------------------------ */

static uint8_t w25q_status(void)
{
  flash_cs(1);
  spi3_xfer(0x05);
  uint8_t s = spi3_xfer(0xFF);
  flash_cs(0);
  return s;
}

static void w25q_wait(void)
{
  while (w25q_status() & 0x01u) {
  }
}

static void w25q_write_enable(void)
{
  flash_cs(1);
  spi3_xfer(0x06);
  flash_cs(0);
}

static void w25q_erase_4k(uint32_t addr)
{
  w25q_write_enable();
  flash_cs(1);
  spi3_xfer(0x20);
  spi3_xfer((uint8_t)(addr >> 16));
  spi3_xfer((uint8_t)(addr >> 8));
  spi3_xfer((uint8_t)addr);
  flash_cs(0);
  w25q_wait();
}

static void w25q_page_program(uint32_t addr, const uint8_t *data, uint32_t len)
{
  w25q_write_enable();
  flash_cs(1);
  spi3_xfer(0x02);
  spi3_xfer((uint8_t)(addr >> 16));
  spi3_xfer((uint8_t)(addr >> 8));
  spi3_xfer((uint8_t)addr);
  for (uint32_t i = 0; i < len; i++) {
    spi3_xfer(data[i]);
  }
  flash_cs(0);
  w25q_wait();
}

static void w25q_read(uint32_t addr, uint8_t *data, uint32_t len)
{
  flash_cs(1);
  spi3_xfer(0x03);
  spi3_xfer((uint8_t)(addr >> 16));
  spi3_xfer((uint8_t)(addr >> 8));
  spi3_xfer((uint8_t)addr);
  for (uint32_t i = 0; i < len; i++) {
    data[i] = spi3_xfer(0xFF);
  }
  flash_cs(0);
}

/* ------------------------------------------------------------------ */
/* CRC32                                                              */
/* ------------------------------------------------------------------ */

static uint32_t crc32_byte(uint32_t crc, uint8_t b)
{
  crc ^= b;
  for (int i = 0; i < 8; i++) {
    uint32_t mask = (uint32_t)(-(int32_t)(crc & 1u));
    crc = (crc >> 1) ^ (0xEDB88320u & mask);
  }
  return crc;
}

/* ------------------------------------------------------------------ */
/* Update protocol                                                    */
/* ------------------------------------------------------------------ */

int dso510_update_active(void)
{
  return g_update_active;
}

int dso510_update_begin(uint32_t length, uint32_t crc32)
{
  if (length < 0x1000u || length > DSO510_UPDATE_MAX_LEN) {
    uart_puts("update: length must be 4K..0x45480\r\n");
    return -1;
  }

  uart_puts("update: erasing staging area...\r\n");
  for (uint32_t off = 0; off < length; off += W25Q_SECTOR_SIZE) {
    w25q_erase_4k(DSO510_UPDATE_STAGE + off);
  }

  g_update_len = length;
  g_update_expected_crc = crc32;
  g_update_crc = 0xFFFFFFFFu;
  g_update_received = 0;
  g_update_addr = DSO510_UPDATE_STAGE;
  g_update_page_len = 0;
  g_update_active = 1;

  uart_puts("READY\r\n");
  return 0;
}

static void update_finish(void)
{
  g_update_active = 0;

  uint32_t crc = g_update_crc ^ 0xFFFFFFFFu;
  if (crc != g_update_expected_crc) {
    uart_printf("update: CRC fail (got %08lX want %08lX)\r\n",
                (unsigned long)crc,
                (unsigned long)g_update_expected_crc);
    return;
  }

  uint8_t header[8];
  w25q_read(DSO510_UPDATE_STAGE, header, sizeof(header));
  uint32_t sp = (uint32_t)header[0] | ((uint32_t)header[1] << 8) |
                ((uint32_t)header[2] << 16) | ((uint32_t)header[3] << 24);
  uint32_t pc = (uint32_t)header[4] | ((uint32_t)header[5] << 8) |
                ((uint32_t)header[6] << 16) | ((uint32_t)header[7] << 24);

  if ((sp & 0xFFF00000u) != 0x20000000u ||
      pc < 0x08007000u || pc >= 0x08007000u + DSO510_UPDATE_MAX_LEN) {
    uart_printf("update: bad image header (sp=%08lX pc=%08lX)\r\n",
                (unsigned long)sp, (unsigned long)pc);
    return;
  }

  uart_puts("update: OK, programming internal flash...\r\n");
  for (int i = 0; i < 20; i++) {
    usb_serial_poll();
    delay_ms(10);
  }

  usb_serial_shutdown();
  dso510_update_apply(DSO510_UPDATE_STAGE, (g_update_len + 3u) & ~3u);
}

void dso510_update_poll(void)
{
  if (!g_update_active) {
    return;
  }

  int c;
  while ((c = usb_serial_getc()) >= 0) {
    g_update_page[g_update_page_len++] = (uint8_t)c;
    g_update_crc = crc32_byte(g_update_crc, (uint8_t)c);
    g_update_received++;

    if (g_update_page_len == W25Q_PAGE_SIZE ||
        g_update_received == g_update_len) {
      w25q_page_program(g_update_addr, g_update_page, g_update_page_len);
      g_update_addr += g_update_page_len;
      g_update_page_len = 0;
    }

    if (g_update_received == g_update_len) {
      break;
    }
  }

  if (g_update_received == g_update_len) {
    update_finish();
  }
}

/* ------------------------------------------------------------------ */
/* RAM-resident internal flash programmer                             */
/* ------------------------------------------------------------------ */

#define UPD_SPI_STS   (*(volatile uint32_t *)0x40003C08u)
#define UPD_SPI_DT    (*(volatile uint32_t *)0x40003C0Cu)
#define UPD_GPIO_CLR  (*(volatile uint32_t *)0x40011414u)
#define UPD_GPIO_SCR  (*(volatile uint32_t *)0x40011410u)
#define UPD_CS_LOW()  do { UPD_GPIO_CLR = (1u << 12); } while (0)
#define UPD_CS_HIGH() do { UPD_GPIO_SCR = (1u << 12); } while (0)

#define UPD_SPI_XFER(d) ({ \
  while (!(UPD_SPI_STS & (1u << 1))) { } \
  UPD_SPI_DT = (uint8_t)(d); \
  while (!(UPD_SPI_STS & (1u << 0))) { } \
  (uint8_t)UPD_SPI_DT; \
})

#define UPD_FLASH_STS    (*(volatile uint32_t *)0x4002200Cu)
#define UPD_FLASH_CTRL   (*(volatile uint32_t *)0x40022010u)
#define UPD_FLASH_ADDR   (*(volatile uint32_t *)0x40022014u)
#define UPD_FLASH_UNLOCK (*(volatile uint32_t *)0x40022004u)

#define UPD_FLASH_WAIT() do { \
  for (volatile uint32_t _i = 0; _i < 1000000u; _i++) { \
    if ((UPD_FLASH_STS & 1u) == 0u) break; \
  } \
} while (0)

#define UPD_FLASH_ERASE(a) do { \
  UPD_FLASH_WAIT(); \
  UPD_FLASH_STS = 0x34u; \
  UPD_FLASH_CTRL |= 0x02u; \
  UPD_FLASH_ADDR = (a); \
  UPD_FLASH_CTRL |= 0x40u; \
  UPD_FLASH_WAIT(); \
  UPD_FLASH_CTRL &= ~0x02u; \
} while (0)

#define UPD_FLASH_PROGRAM(a, w) do { \
  UPD_FLASH_WAIT(); \
  UPD_FLASH_STS = 0x34u; \
  UPD_FLASH_CTRL |= 0x01u; \
  UPD_FLASH_ADDR = (a); \
  *(volatile uint32_t *)(a) = (w); \
  UPD_FLASH_WAIT(); \
  UPD_FLASH_CTRL &= ~0x01u; \
} while (0)

#define UPD_W25Q_READ(a, buf, n) do { \
  UPD_CS_LOW(); \
  (void)UPD_SPI_XFER(0x03); \
  (void)UPD_SPI_XFER((uint8_t)((a) >> 16)); \
  (void)UPD_SPI_XFER((uint8_t)((a) >> 8)); \
  (void)UPD_SPI_XFER((uint8_t)(a)); \
  for (uint32_t _i = 0; _i < (n); _i++) { \
    (buf)[_i] = UPD_SPI_XFER(0xFF); \
  } \
  UPD_CS_HIGH(); \
} while (0)

void ram_program_app(uint32_t stage, uint32_t length);

__attribute__((noinline, section(".ramfunc")))
void ram_program_app(uint32_t stage, uint32_t length)
{
  uint8_t buf[W25Q_PAGE_SIZE];
  uint32_t app = 0x08007000u;
  uint32_t end = app + ((length + 2047u) & ~2047u);
  int error = 0;

  __asm volatile("cpsid i");

  /* Unlock the internal flash. */
  UPD_FLASH_UNLOCK = 0x45670123u;
  UPD_FLASH_UNLOCK = 0xCDEF89ABu;
  for (volatile uint32_t i = 0; i < 1000000u; i++) {
    if ((UPD_FLASH_CTRL & 0x80u) == 0u) break;
  }

  /* Erase the application region only (0x08007000 onward). */
  for (uint32_t a = app; a < end; a += 2048u) {
    UPD_FLASH_ERASE(a);
  }

  /* Copy the staged image into internal flash. */
  uint32_t w25 = stage;
  for (uint32_t a = app; a < app + length; ) {
    uint32_t chunk = app + length - a;
    if (chunk > W25Q_PAGE_SIZE) chunk = W25Q_PAGE_SIZE;
    UPD_W25Q_READ(w25, buf, chunk);
    w25 += chunk;

    for (uint32_t i = 0; i < chunk; i += 4u) {
      uint32_t word = (uint32_t)buf[i] |
                      ((uint32_t)buf[i + 1] << 8) |
                      ((uint32_t)buf[i + 2] << 16) |
                      ((uint32_t)buf[i + 3] << 24);
      UPD_FLASH_PROGRAM(a + i, word);
      if (*(volatile uint32_t *)(a + i) != word) {
        error = 1;
        break;
      }
    }
    if (error) break;
    a += chunk;
  }

  UPD_FLASH_CTRL |= 0x80u;

  if (!error) {
    uint32_t sp = *(volatile uint32_t *)0x08007000u;
    uint32_t pc = *(volatile uint32_t *)0x08007004u;
    if ((sp & 0xFFF00000u) == 0x20000000u &&
        pc >= 0x08007000u && pc < 0x08007000u + DSO510_UPDATE_MAX_LEN) {
      *(volatile uint32_t *)0xE000ED08u = 0x08007000u;
      /* We are running as a FreeRTOS task, i.e. thread mode on PSP.  The new
       * image must not inherit that stack: its .bss zeroing and its own heap
       * allocations would overlap it.  Switch thread mode back to MSP before
       * handing over.  The new Reset_Handler does this too, but an image built
       * before that fix must also boot. */
      __asm volatile("mov r0, #0\n\tmsr control, r0\n\tisb"
                     ::: "r0", "memory");
      __asm volatile("msr msp, %0" : : "r"(sp));
      __asm volatile("bx %0" : : "r"(pc));
    }
  }

  while (1) {
  }
}

void dso510_update_apply(uint32_t stage, uint32_t length)
{
  ram_program_app(stage, length);
  while (1) {
  }
}
