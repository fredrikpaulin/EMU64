#ifndef VIC_H
#define VIC_H

#include <stdint.h>
#include <stdbool.h>

/* VIC-II base address */
#define VIC_BASE 0xD000

/* VIC-II register offsets */
#define VIC_SPR0X    0x00  /* Sprite 0 X position */
#define VIC_SPR0Y    0x01  /* Sprite 0 Y position */
/* ... sprites 1-7 at 0x02-0x0F ... */
#define VIC_SPRXMSB  0x10  /* Sprite X MSBs */
#define VIC_CTRL1    0x11  /* Control register 1 (bit 7 = raster MSB) */
#define VIC_RASTER   0x12  /* Raster counter / compare value */
#define VIC_LPNX     0x13  /* Light pen X */
#define VIC_LPNY     0x14  /* Light pen Y */
#define VIC_SPREN    0x15  /* Sprite enable */
#define VIC_CTRL2    0x16  /* Control register 2 */
#define VIC_SPRYE    0x17  /* Sprite Y expand */
#define VIC_MEMPTR   0x18  /* Memory pointers */
#define VIC_IRQSTAT  0x19  /* Interrupt status */
#define VIC_IRQMASK  0x1A  /* Interrupt enable mask */
#define VIC_SPRDP    0x1B  /* Sprite data priority */
#define VIC_SPRMC    0x1C  /* Sprite multicolor */
#define VIC_SPRXE    0x1D  /* Sprite X expand */
#define VIC_SPRSPR   0x1E  /* Sprite-sprite collision */
#define VIC_SPRDATA  0x1F  /* Sprite-data collision */
#define VIC_BORDER   0x20  /* Border color */
#define VIC_BG0      0x21  /* Background color 0 */
#define VIC_BG1      0x22  /* Background color 1 */
#define VIC_BG2      0x23  /* Background color 2 */
#define VIC_BG3      0x24  /* Background color 3 */
#define VIC_SPRMC0   0x25  /* Sprite multicolor 0 */
#define VIC_SPRMC1   0x26  /* Sprite multicolor 1 */
/* Sprite colors at 0x27-0x2E */

/* IRQ status/mask bits */
#define VIC_IRQ_RASTER  0x01  /* Raster compare IRQ */
#define VIC_IRQ_SPRITE  0x02  /* Sprite-sprite collision IRQ */
#define VIC_IRQ_DATA    0x04  /* Sprite-data collision IRQ */
#define VIC_IRQ_LPEN    0x08  /* Light pen IRQ */
#define VIC_IRQ_ANY     0x80  /* Any IRQ occurred (read) */

/* Timing constants (PAL) */
#define VIC_CYCLES_PER_LINE  63
#define VIC_LINES_PER_FRAME  312

typedef struct {
    /* Control registers */
    uint8_t ctrl1;           /* $D011: Control 1 (bit 7 = raster MSB for compare) */
    uint8_t ctrl2;           /* $D016: Control 2 */
    uint8_t memptr;          /* $D018: Memory pointers */

    /* Color registers */
    uint8_t border;          /* $D020: Border color */
    uint8_t bgcolor[4];      /* $D021-$D024: Background colors */

    /* Interrupt state */
    uint8_t irq_status;      /* $D019: IRQ flags */
    uint8_t irq_mask;        /* $D01A: IRQ enable mask */
    uint16_t raster_compare; /* Raster line for IRQ (9-bit) */
    bool irq_pending;        /* IRQ output line */

    /* Cycle tracking for raster calculation */
    uint64_t total_cycles;   /* Total CPU cycles */
} VIC;

/* Initialize VIC to power-on state */
void vic_init(VIC *vic);

/* Reset VIC */
void vic_reset(VIC *vic);

/* Update VIC with current CPU cycle count */
void vic_update(VIC *vic, uint64_t total_cycles);

/* Read VIC register (reg = 0-63, but only 0-46 are valid) */
uint8_t vic_read(VIC *vic, uint8_t reg);

/* Write VIC register */
void vic_write(VIC *vic, uint8_t reg, uint8_t val);

/* Get current raster line (0-311) */
uint16_t vic_get_raster(VIC *vic);

#endif /* VIC_H */
