/*
 * Minimal AT32F403A register map for the DSO-510 custom firmware.
 * Recovered from the DSO-510 application and the AT32F403A/407 vendor headers.
 */
#ifndef AT32F403A_MIN_H
#define AT32F403A_MIN_H

#include <stdint.h>

#define __IO volatile
#define __I  volatile const
#define __O  volatile

/* ------------------------------------------------------------------ */
/* Core / system                                                       */
/* ------------------------------------------------------------------ */
#define SCB_VTOR      (*(__IO uint32_t *)0xE000ED08u)
#define SCB_CPACR     (*(__IO uint32_t *)0xE000ED88u)
#define SCB_AIRCR     (*(__IO uint32_t *)0xE000ED0Cu)
#define SYST_CSR      (*(__IO uint32_t *)0xE000E010u)
#define SYST_RVR      (*(__IO uint32_t *)0xE000E014u)
#define SYST_CVR      (*(__IO uint32_t *)0xE000E018u)
#define NVIC_ISER0    (*(__IO uint32_t *)0xE000E100u)
#define NVIC_ISER1    (*(__IO uint32_t *)0xE000E104u)
#define NVIC_ICER0    (*(__IO uint32_t *)0xE000E180u)
#define NVIC_ICPR0    (*(__IO uint32_t *)0xE000E280u)
#define NVIC_IPR8     (*(__IO uint8_t  *)0xE000E408u) /* IRQ 8 = EXINT2 */

/* ------------------------------------------------------------------ */
/* CRM - clock and reset management                                    */
/* ------------------------------------------------------------------ */
#ifndef CRM_BASE
#define CRM_BASE      0x40021000u
#endif
#define CRM_CTRL      (*(__IO uint32_t *)(CRM_BASE + 0x00))
#define CRM_CFG       (*(__IO uint32_t *)(CRM_BASE + 0x04))
#define CRM_CLKINT    (*(__IO uint32_t *)(CRM_BASE + 0x08))
#define CRM_APB2RST   (*(__IO uint32_t *)(CRM_BASE + 0x0C))
#define CRM_APB1RST   (*(__IO uint32_t *)(CRM_BASE + 0x10))
#define CRM_AHBEN     (*(__IO uint32_t *)(CRM_BASE + 0x14))
#define CRM_APB2EN    (*(__IO uint32_t *)(CRM_BASE + 0x18))
#define CRM_APB1EN    (*(__IO uint32_t *)(CRM_BASE + 0x1C))
#define CRM_BPDC      (*(__IO uint32_t *)(CRM_BASE + 0x20))
#define CRM_CTRLSTS   (*(__IO uint32_t *)(CRM_BASE + 0x24))
#define CRM_AHBRST    (*(__IO uint32_t *)(CRM_BASE + 0x28))
#define CRM_MISC1     (*(__IO uint32_t *)(CRM_BASE + 0x30))
#define CRM_MISC2     (*(__IO uint32_t *)(CRM_BASE + 0x50))
#define CRM_MISC3     (*(__IO uint32_t *)(CRM_BASE + 0x54))
#define CRM_INTMAP    (*(__IO uint32_t *)(CRM_BASE + 0x5C))

#define CRM_CTRL_HICKEN      (1u << 0)
#define CRM_CTRL_HICKSTBL    (1u << 1)
#define CRM_CTRL_HEXTEN      (1u << 16)
#define CRM_CTRL_HEXTSTBL    (1u << 17)
#define CRM_CTRL_CFDEN       (1u << 19)
#define CRM_CTRL_PLLEN       (1u << 24)
#define CRM_CTRL_PLLSTBL     (1u << 25)
#define CRM_CFG_SCLKSEL_MASK (3u << 0)
#define CRM_CFG_SCLKSTS_MASK (3u << 2)
#define CRM_CFG_PLLRCS       (1u << 16)
#define CRM_CFG_PLLHEXTDIV   (1u << 17)
#define CRM_CFG_PLLRANGE     (1u << 31)

#define CRM_AHBEN_XMC        (1u << 8)
#define CRM_AHBEN_DMA1       (1u << 0)
#define CRM_AHBEN_DMA2       (1u << 1)

#define CRM_APB2EN_IOMUX     (1u << 0)
#define CRM_APB2EN_GPIOA     (1u << 2)
#define CRM_APB2EN_GPIOB     (1u << 3)
#define CRM_APB2EN_GPIOC     (1u << 4)
#define CRM_APB2EN_GPIOD     (1u << 5)
#define CRM_APB2EN_GPIOE     (1u << 6)
#define CRM_APB2EN_ADC1      (1u << 9)
#define CRM_APB2EN_USART1    (1u << 14)
#define CRM_APB2EN_TMR9      (1u << 19)
#define CRM_APB2EN_TMR11     (1u << 21)

#define CRM_APB1EN_TMR6      (1u << 4)
#define CRM_APB1EN_SPI3      (1u << 15)
#define CRM_APB1EN_DAC       (1u << 29)
#define CRM_APB1EN_USB       (1u << 23)
#define CRM_APB1RST_USB      (1u << 23)
#define CRM_MISC1_HICK48     (1u << 25)
#define CRM_MISC3_HICK_USB   (1u << 8)
#define CRM_MISC3_HICK_SCLK  (1u << 9)

/* ------------------------------------------------------------------ */
/* GPIO                                                               */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t cfglr;   /* 0x00 */
  __IO uint32_t cfghr;   /* 0x04 */
  __IO uint32_t idt;     /* 0x08 */
  __IO uint32_t odt;     /* 0x0C */
  __IO uint32_t scr;     /* 0x10 */
  __IO uint32_t clr;     /* 0x14 */
  __IO uint32_t wpr;     /* 0x18 */
  __IO uint32_t rsv[8];  /* 0x1C..0x38 */
  __IO uint32_t hdrv;    /* 0x3C */
} GPIO_Type;

#define GPIOA   ((GPIO_Type *)0x40010800u)
#define GPIOB   ((GPIO_Type *)0x40010C00u)
#define GPIOC   ((GPIO_Type *)0x40011000u)
#define GPIOD   ((GPIO_Type *)0x40011400u)
#define GPIOE   ((GPIO_Type *)0x40011800u)

/* CFG nibble values used by the vendor gpio_init() */
#define GPIO_CFG_ANALOG       0x0u
#define GPIO_CFG_IN_FLOAT     0x4u
#define GPIO_CFG_IN_PULL      0x8u
#define GPIO_CFG_OUT_PP       0x1u  /* output, push-pull, 10 MHz */
#define GPIO_CFG_OUT_OD       0x5u  /* output, open-drain, 10 MHz */
#define GPIO_CFG_AF_PP        0x9u  /* alternate function, push-pull, 10 MHz */
#define GPIO_CFG_AF_OD        0xDu  /* alternate function, open-drain, 10 MHz */

/* IOMUX external-interrupt line selector: 4 bits per line, 0=A .. 6=G. */
#define IOMUX_EXINTC1  (*(__IO uint32_t *)0x40010008u) /* EXINT0..3 */

/* EXINT - external interrupt lines 0..19 (APB2 0x40010400). */
typedef struct {
  __IO uint32_t inten;   /* 0x00 interrupt enable */
  __IO uint32_t evten;   /* 0x04 event enable */
  __IO uint32_t polcfg1; /* 0x08 rising edge */
  __IO uint32_t polcfg2; /* 0x0C falling edge */
  __IO uint32_t swtrg;   /* 0x10 software trigger */
  __IO uint32_t intsts;  /* 0x14 pending, write 1 to clear */
} EXINT_Type;

#define EXINT ((EXINT_Type *)0x40010400u)

/* ------------------------------------------------------------------ */
/* USART1                                                             */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t sts;     /* 0x00 */
  __IO uint32_t dt;      /* 0x04 */
  __IO uint32_t baudr;   /* 0x08 */
  __IO uint32_t ctrl1;   /* 0x0C */
  __IO uint32_t ctrl2;   /* 0x10 */
  __IO uint32_t ctrl3;   /* 0x14 */
  __IO uint32_t gdiv;    /* 0x18 */
} USART_Type;

#define USART1  ((USART_Type *)0x40013800u)
#define USART_STS_RDBF  (1u << 5)
#define USART_STS_TDC   (1u << 6)
#define USART_STS_TDBE  (1u << 7)
#define USART_CTRL1_RE  (1u << 2)
#define USART_CTRL1_TE  (1u << 3)
#define USART_CTRL1_RDBFIEN (1u << 5)
#define USART_CTRL1_UEN (1u << 13)

/* ------------------------------------------------------------------ */
/* SPI3                                                               */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t ctrl1;   /* 0x00 */
  __IO uint32_t ctrl2;   /* 0x04 */
  __IO uint32_t sts;     /* 0x08 */
  __IO uint32_t dt;      /* 0x0C */
  __IO uint32_t cpoly;   /* 0x10 */
  __IO uint32_t rcrc;    /* 0x14 */
  __IO uint32_t tcrc;    /* 0x18 */
  __IO uint32_t i2sctrl; /* 0x1C */
  __IO uint32_t i2sclk;  /* 0x20 */
} SPI_Type;

#define SPI3  ((SPI_Type *)0x40003C00u)
#define SPI_CTRL1_CLKPHA  (1u << 0)
#define SPI_CTRL1_CLKPOL  (1u << 1)
#define SPI_CTRL1_MSTEN   (1u << 2)
#define SPI_CTRL1_MDIV_L(v) (((v) & 7u) << 3)
#define SPI_CTRL1_SPIEN   (1u << 6)
#define SPI_CTRL1_LTF     (1u << 7)
#define SPI_CTRL1_SWCSIL  (1u << 8)
#define SPI_CTRL1_SWCSEN  (1u << 9)
#define SPI_CTRL1_FBN     (1u << 11)
#define SPI_STS_RDBF      (1u << 0)
#define SPI_STS_TDBE      (1u << 1)

/* ------------------------------------------------------------------ */
/* XMC / LCD 8080 bus                                                 */
/* ------------------------------------------------------------------ */
#define XMC_BASE          0xA0000000u
#define XMC_BK1CTRL1      (*(__IO uint32_t *)(XMC_BASE + 0x000))
#define XMC_BK1TMG1       (*(__IO uint32_t *)(XMC_BASE + 0x004))
#define XMC_BK1TMGWR1     (*(__IO uint32_t *)(XMC_BASE + 0x104))
#define XMC_EXT1          (*(__IO uint32_t *)(XMC_BASE + 0x220))

#define LCD_CMD   (*(__IO uint16_t *)0x6001FFFEu)
#define LCD_DATA  (*(__IO uint16_t *)0x60020000u)

/* ------------------------------------------------------------------ */
/* DAC                                                                */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t ctrl;      /* 0x00 */
  __IO uint32_t swtrg;     /* 0x04 */
  __IO uint32_t d1dth12r;  /* 0x08 */
  __IO uint32_t d1dth12l;  /* 0x0C */
  __IO uint32_t d1dth8r;   /* 0x10 */
  __IO uint32_t d2dth12r;  /* 0x14 */
  __IO uint32_t d2dth12l;  /* 0x18 */
  __IO uint32_t d2dth8r;   /* 0x1C */
  __IO uint32_t ddth12r;   /* 0x20 */
  __IO uint32_t ddth12l;   /* 0x24 */
  __IO uint32_t ddth8r;    /* 0x28 */
  __IO uint32_t d1odt;     /* 0x2C */
  __IO uint32_t d2odt;     /* 0x30 */
} DAC_Type;

#define DAC  ((DAC_Type *)0x40007400u)
#define DAC_CTRL_D1EN      (1u << 0)
#define DAC_CTRL_D1OBDIS   (1u << 1)
#define DAC_CTRL_D1TRGEN   (1u << 2)
#define DAC_CTRL_D1DMAEN   (1u << 12)

/* TMR IDEN: overflow (update) DMA request enable, bit 8 in the SVD. */
#define TMR_IDEN_OVFDEN    (1u << 8)

/* ------------------------------------------------------------------ */
/* TMR6                                                               */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t ctrl1;   /* 0x00 */
  __IO uint32_t ctrl2;   /* 0x04 */
  __IO uint32_t stctrl;  /* 0x08 */
  __IO uint32_t iden;    /* 0x0C */
  __IO uint32_t ists;    /* 0x10 */
  __IO uint32_t swevt;   /* 0x14 */
  __IO uint32_t cm1;     /* 0x18 */
  __IO uint32_t cm2;     /* 0x1C */
  __IO uint32_t cctrl;   /* 0x20 */
  __IO uint32_t cval;    /* 0x24 */
  __IO uint32_t div;     /* 0x28 */
  __IO uint32_t pr;      /* 0x2C */
  __IO uint32_t rsv;     /* 0x30 */
  __IO uint32_t c1dt;    /* 0x34 */
  __IO uint32_t c2dt;    /* 0x38 */
  __IO uint32_t c3dt;    /* 0x3C */
  __IO uint32_t c4dt;    /* 0x40 */
  __IO uint32_t brk;     /* 0x44 */
  __IO uint32_t dmactrl; /* 0x48 */
  __IO uint32_t dmadt;   /* 0x4C */
} TMR_Type;

#define TMR3   ((TMR_Type *)0x40000400u)
#define TMR4   ((TMR_Type *)0x40000800u)
#define TMR5   ((TMR_Type *)0x40000C00u)
#define TMR6   ((TMR_Type *)0x40001000u)
#define TMR14  ((TMR_Type *)0x40002000u)
#define TMR9   ((TMR_Type *)0x40014C00u)
#define TMR11  ((TMR_Type *)0x40015400u)

/* ------------------------------------------------------------------ */
/* DMA                                                                */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t ctrl;    /* 0x00 */
  __IO uint32_t dtcnt;   /* 0x04 */
  __IO uint32_t paddr;   /* 0x08 */
  __IO uint32_t maddr;   /* 0x0C */
} DMA_Channel_Type;

#define DMA1_BASE     0x40020000u
#define DMA2_BASE     0x40020400u
#define DMA_STS(base)      (*(__IO uint32_t *)((base) + 0x00))
#define DMA_CLR(base)      (*(__IO uint32_t *)((base) + 0x04))
#define DMA_SRC_SEL0(base) (*(__IO uint32_t *)((base) + 0xA0))
#define DMA_SRC_SEL1(base) (*(__IO uint32_t *)((base) + 0xA4))
#define DMA_CH(base, n)    ((DMA_Channel_Type *)((base) + 0x08u + 0x14u * ((n) - 1u)))

/* ------------------------------------------------------------------ */
/* ADC1                                                               */
/* ------------------------------------------------------------------ */
typedef struct {
  __IO uint32_t sts;     /* 0x00 */
  __IO uint32_t ctrl1;   /* 0x04 */
  __IO uint32_t ctrl2;   /* 0x08 */
  __IO uint32_t spt1;    /* 0x0C */
  __IO uint32_t spt2;    /* 0x10 */
  __IO uint32_t pcdto1;  /* 0x14 */
  __IO uint32_t pcdto2;  /* 0x18 */
  __IO uint32_t pcdto3;  /* 0x1C */
  __IO uint32_t pcdto4;  /* 0x20 */
  __IO uint32_t vmhb;    /* 0x24 */
  __IO uint32_t vmlb;    /* 0x28 */
  __IO uint32_t osq1;    /* 0x2C */
  __IO uint32_t osq2;    /* 0x30 */
  __IO uint32_t osq3;    /* 0x34 */
  __IO uint32_t psq;     /* 0x38 */
  __IO uint32_t pdt1;    /* 0x3C */
  __IO uint32_t pdt2;    /* 0x40 */
  __IO uint32_t pdt3;    /* 0x44 */
  __IO uint32_t pdt4;    /* 0x48 */
  __IO uint32_t odt;     /* 0x4C */
} ADC_Type;

#define ADC1  ((ADC_Type *)0x40012400u)

/*
 * Bits used by the battery reader.  Names and positions follow the
 * AT32F403A/407 ADC chapter; the sequence layout differs from STM32: OSQ3
 * holds OSN1..OSN6, OSQ1 holds OSN13..OSN16 and OCLEN.
 */
#define ADC_STS_OCCE          (1u << 1)   /* ordinary conversion end */
#define ADC_CTRL1_SQEN        (1u << 8)   /* sequence mode enable */
#define ADC_CTRL2_ADCEN       (1u << 0)   /* A/D converter enable */
#define ADC_CTRL2_RPEN        (1u << 1)   /* repeat mode; unused, we read one-shot */
#define ADC_CTRL2_ADCAL       (1u << 2)   /* calibration, reads 0 when done */
#define ADC_CTRL2_ADCALINIT   (1u << 3)   /* calibration init, reads 0 when done */
#define ADC_CTRL2_DTALIGN     (1u << 11)  /* 0 = right aligned */
#define ADC_CTRL2_OCTEN       (1u << 20)  /* trigger mode, ordinary group */
#define ADC_CTRL2_OCSWTRG     (1u << 22)  /* software trigger, ordinary group */
#define ADC_CTRL2_OCTESEL_L(v) (((v) & 7u) << 17)
#define ADC_CTRL2_OCTESEL_H   (1u << 25)
#define ADC_SPT1_CSPT(c, v)   (((v) & 7u) << (((c) - 10u) * 3u)) /* ch 10..17 */
#define ADC_OSQ1_OCLEN_MASK   (0xFu << 20) /* conversions - 1 */
#define ADC_OSQ1_OCLEN(v)     (((v) & 0xFu) << 20)
#define ADC_OSQ3_OSN1(v)      ((v) & 0x1Fu)

/* ------------------------------------------------------------------ */
/* Convenience                                                        */
/* ------------------------------------------------------------------ */
#define REG32(addr) (*(__IO uint32_t *)(addr))

#endif /* AT32F403A_MIN_H */
