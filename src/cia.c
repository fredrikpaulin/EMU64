#include "cia.h"
#include <string.h>

void cia_init(CIA *cia) {
    memset(cia, 0, sizeof(CIA));
    cia->latch_a = 0xFFFF;
    cia->latch_b = 0xFFFF;
    cia->timer_a = 0xFFFF;
    cia->timer_b = 0xFFFF;
}

void cia_reset(CIA *cia) {
    cia_init(cia);
}

/* Check if any enabled interrupt is active */
static void cia_update_irq(CIA *cia) {
    cia->irq_pending = (cia->icr_data & cia->icr_mask & 0x1F) != 0;
}

uint8_t cia_read(CIA *cia, uint8_t reg) {
    switch (reg & 0x0F) {
        case CIA_PRA:
            return cia->pra;
        case CIA_PRB:
            return cia->prb;
        case CIA_DDRA:
            return cia->ddra;
        case CIA_DDRB:
            return cia->ddrb;
        case CIA_TALO:
            return cia->timer_a & 0xFF;
        case CIA_TAHI:
            return (cia->timer_a >> 8) & 0xFF;
        case CIA_TBLO:
            return cia->timer_b & 0xFF;
        case CIA_TBHI:
            return (cia->timer_b >> 8) & 0xFF;
        case CIA_TOD10:
        case CIA_TODSEC:
        case CIA_TODMIN:
        case CIA_TODHR:
            /* TOD not implemented, return 0 */
            return 0;
        case CIA_SDR:
            /* Serial data not implemented */
            return 0;
        case CIA_ICR: {
            /* Reading ICR returns flags and clears them */
            uint8_t val = cia->icr_data;
            if (val & cia->icr_mask & 0x1F) {
                val |= ICR_IR;  /* Set bit 7 if any enabled interrupt */
            }
            cia->icr_data = 0;
            cia->irq_pending = false;
            return val;
        }
        case CIA_CRA:
            return cia->cra;
        case CIA_CRB:
            return cia->crb;
        default:
            return 0;
    }
}

void cia_write(CIA *cia, uint8_t reg, uint8_t val) {
    switch (reg & 0x0F) {
        case CIA_PRA:
            cia->pra = val;
            break;
        case CIA_PRB:
            cia->prb = val;
            break;
        case CIA_DDRA:
            cia->ddra = val;
            break;
        case CIA_DDRB:
            cia->ddrb = val;
            break;
        case CIA_TALO:
            cia->latch_a = (cia->latch_a & 0xFF00) | val;
            break;
        case CIA_TAHI:
            cia->latch_a = (cia->latch_a & 0x00FF) | (val << 8);
            /* If timer not running, load latch into timer */
            if (!(cia->cra & CRA_START)) {
                cia->timer_a = cia->latch_a;
            }
            break;
        case CIA_TBLO:
            cia->latch_b = (cia->latch_b & 0xFF00) | val;
            break;
        case CIA_TBHI:
            cia->latch_b = (cia->latch_b & 0x00FF) | (val << 8);
            /* If timer not running, load latch into timer */
            if (!(cia->crb & CRB_START)) {
                cia->timer_b = cia->latch_b;
            }
            break;
        case CIA_TOD10:
        case CIA_TODSEC:
        case CIA_TODMIN:
        case CIA_TODHR:
            /* TOD not implemented */
            break;
        case CIA_SDR:
            /* Serial data not implemented */
            break;
        case CIA_ICR:
            /* Writing ICR sets or clears mask bits */
            if (val & ICR_IR) {
                /* Bit 7 = 1: Set bits specified by bits 0-4 */
                cia->icr_mask |= (val & 0x1F);
            } else {
                /* Bit 7 = 0: Clear bits specified by bits 0-4 */
                cia->icr_mask &= ~(val & 0x1F);
            }
            cia_update_irq(cia);
            break;
        case CIA_CRA:
            /* Force load if LOAD bit set */
            if (val & CRA_LOAD) {
                cia->timer_a = cia->latch_a;
                val &= ~CRA_LOAD;  /* LOAD is strobe, don't store */
            }
            cia->cra = val;
            break;
        case CIA_CRB:
            /* Force load if LOAD bit set */
            if (val & CRB_LOAD) {
                cia->timer_b = cia->latch_b;
                val &= ~CRB_LOAD;  /* LOAD is strobe, don't store */
            }
            cia->crb = val;
            break;
    }
}

void cia_update(CIA *cia, int cycles) {
    /* Update Timer A if running and counting PHI2 */
    if ((cia->cra & CRA_START) && !(cia->cra & CRA_INMODE)) {
        while (cycles > 0) {
            if ((uint16_t)cycles >= cia->timer_a) {
                /* Timer underflows */
                cycles -= cia->timer_a + 1;
                cia->icr_data |= ICR_TA;
                cia_update_irq(cia);

                /* Reload from latch */
                cia->timer_a = cia->latch_a;

                /* Stop if one-shot mode */
                if (cia->cra & CRA_RUNMODE) {
                    cia->cra &= ~CRA_START;
                    break;
                }
            } else {
                cia->timer_a -= cycles;
                break;
            }
        }
    }

    /* Update Timer B based on input mode */
    uint8_t tb_inmode = (cia->crb >> 5) & 0x03;
    if ((cia->crb & CRB_START) && tb_inmode == 0) {
        /* Mode 0: Count PHI2 cycles */
        int tb_cycles = cycles;
        while (tb_cycles > 0) {
            if ((uint16_t)tb_cycles >= cia->timer_b) {
                /* Timer underflows */
                tb_cycles -= cia->timer_b + 1;
                cia->icr_data |= ICR_TB;
                cia_update_irq(cia);

                /* Reload from latch */
                cia->timer_b = cia->latch_b;

                /* Stop if one-shot mode */
                if (cia->crb & CRB_RUNMODE) {
                    cia->crb &= ~CRB_START;
                    break;
                }
            } else {
                cia->timer_b -= tb_cycles;
                break;
            }
        }
    }
    /* Mode 2: Count Timer A underflows is handled in Timer A section */
}
