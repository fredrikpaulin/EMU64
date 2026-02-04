#include "vic.h"
#include <string.h>

void vic_init(VIC *vic) {
    memset(vic, 0, sizeof(VIC));

    /* Default register values (as after power-on) */
    vic->ctrl1 = 0x1B;       /* $D011: Screen on, 25 rows, no scroll */
    vic->ctrl2 = 0xC8;       /* $D016: 40 columns, multicolor off */
    vic->memptr = 0x14;      /* $D018: Default screen at $0400, charset at $1000 */
    vic->border = 0x0E;      /* Light blue border */
    vic->bgcolor[0] = 0x06;  /* Blue background */
}

void vic_reset(VIC *vic) {
    vic_init(vic);
}

void vic_update(VIC *vic, uint64_t total_cycles) {
    uint16_t old_raster = vic_get_raster(vic);
    vic->total_cycles = total_cycles;
    uint16_t new_raster = vic_get_raster(vic);

    /* Check for raster IRQ */
    if (vic->irq_mask & VIC_IRQ_RASTER) {
        /* IRQ triggers when raster crosses compare value */
        if (old_raster != new_raster && new_raster == vic->raster_compare) {
            vic->irq_status |= VIC_IRQ_RASTER;
        }
    }

    /* Update IRQ pending state */
    vic->irq_pending = (vic->irq_status & vic->irq_mask & 0x0F) != 0;
}

uint16_t vic_get_raster(VIC *vic) {
    /* Calculate current raster line from cycle count */
    uint64_t line = (vic->total_cycles / VIC_CYCLES_PER_LINE) % VIC_LINES_PER_FRAME;
    return (uint16_t)line;
}

uint8_t vic_read(VIC *vic, uint8_t reg) {
    uint16_t raster;

    switch (reg & 0x3F) {
        case VIC_CTRL1:
            /* Bit 7 is MSB of current raster line */
            raster = vic_get_raster(vic);
            return (vic->ctrl1 & 0x7F) | ((raster >> 1) & 0x80);

        case VIC_RASTER:
            /* Low 8 bits of current raster line */
            return vic_get_raster(vic) & 0xFF;

        case VIC_CTRL2:
            return vic->ctrl2;

        case VIC_MEMPTR:
            return vic->memptr;

        case VIC_IRQSTAT:
            /* Reading returns status with bit 7 set if any enabled IRQ */
            if (vic->irq_status & vic->irq_mask & 0x0F) {
                return vic->irq_status | VIC_IRQ_ANY;
            }
            return vic->irq_status;

        case VIC_IRQMASK:
            return vic->irq_mask | 0xF0;  /* Upper bits read as 1 */

        case VIC_BORDER:
            return vic->border | 0xF0;    /* Upper bits read as 1 */

        case VIC_BG0:
            return vic->bgcolor[0] | 0xF0;

        case VIC_BG1:
            return vic->bgcolor[1] | 0xF0;

        case VIC_BG2:
            return vic->bgcolor[2] | 0xF0;

        case VIC_BG3:
            return vic->bgcolor[3] | 0xF0;

        /* Sprite positions (return 0 for now) */
        case VIC_SPR0X: case VIC_SPR0Y:
        case 0x02: case 0x03: case 0x04: case 0x05:
        case 0x06: case 0x07: case 0x08: case 0x09:
        case 0x0A: case 0x0B: case 0x0C: case 0x0D:
        case 0x0E: case 0x0F:
        case VIC_SPRXMSB:
        case VIC_LPNX: case VIC_LPNY:
        case VIC_SPREN: case VIC_SPRYE:
        case VIC_SPRDP: case VIC_SPRMC: case VIC_SPRXE:
        case VIC_SPRSPR: case VIC_SPRDATA:
        case VIC_SPRMC0: case VIC_SPRMC1:
        case 0x27: case 0x28: case 0x29: case 0x2A:
        case 0x2B: case 0x2C: case 0x2D: case 0x2E:
            return 0;

        default:
            /* Unused registers return 0xFF */
            return 0xFF;
    }
}

void vic_write(VIC *vic, uint8_t reg, uint8_t val) {
    switch (reg & 0x3F) {
        case VIC_CTRL1:
            vic->ctrl1 = val;
            /* Bit 7 is MSB of raster compare value */
            vic->raster_compare = (vic->raster_compare & 0xFF) | ((val & 0x80) << 1);
            break;

        case VIC_RASTER:
            /* Low 8 bits of raster compare value */
            vic->raster_compare = (vic->raster_compare & 0x100) | val;
            break;

        case VIC_CTRL2:
            vic->ctrl2 = val;
            break;

        case VIC_MEMPTR:
            vic->memptr = val;
            break;

        case VIC_IRQSTAT:
            /* Writing 1 to a bit clears it */
            vic->irq_status &= ~(val & 0x0F);
            vic->irq_pending = (vic->irq_status & vic->irq_mask & 0x0F) != 0;
            break;

        case VIC_IRQMASK:
            vic->irq_mask = val & 0x0F;
            vic->irq_pending = (vic->irq_status & vic->irq_mask & 0x0F) != 0;
            break;

        case VIC_BORDER:
            vic->border = val & 0x0F;
            break;

        case VIC_BG0:
            vic->bgcolor[0] = val & 0x0F;
            break;

        case VIC_BG1:
            vic->bgcolor[1] = val & 0x0F;
            break;

        case VIC_BG2:
            vic->bgcolor[2] = val & 0x0F;
            break;

        case VIC_BG3:
            vic->bgcolor[3] = val & 0x0F;
            break;

        /* Ignore sprite writes for now */
        default:
            break;
    }
}
