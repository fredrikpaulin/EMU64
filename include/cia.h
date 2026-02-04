#ifndef CIA_H
#define CIA_H

#include <stdint.h>
#include <stdbool.h>

/* CIA base addresses */
#define CIA1_BASE 0xDC00
#define CIA2_BASE 0xDD00

/* CIA register offsets (same for both chips) */
#define CIA_PRA   0x00  /* Port A data */
#define CIA_PRB   0x01  /* Port B data */
#define CIA_DDRA  0x02  /* Data direction A */
#define CIA_DDRB  0x03  /* Data direction B */
#define CIA_TALO  0x04  /* Timer A low byte */
#define CIA_TAHI  0x05  /* Timer A high byte */
#define CIA_TBLO  0x06  /* Timer B low byte */
#define CIA_TBHI  0x07  /* Timer B high byte */
#define CIA_TOD10 0x08  /* TOD 10ths of seconds */
#define CIA_TODSEC 0x09 /* TOD seconds */
#define CIA_TODMIN 0x0A /* TOD minutes */
#define CIA_TODHR 0x0B  /* TOD hours */
#define CIA_SDR   0x0C  /* Serial data register */
#define CIA_ICR   0x0D  /* Interrupt control register */
#define CIA_CRA   0x0E  /* Control register A */
#define CIA_CRB   0x0F  /* Control register B */

/* Control register A bits */
#define CRA_START    0x01  /* Start timer A */
#define CRA_PBON     0x02  /* Timer A output on PB6 */
#define CRA_OUTMODE  0x04  /* Toggle (1) or pulse (0) */
#define CRA_RUNMODE  0x08  /* One-shot (1) or continuous (0) */
#define CRA_LOAD     0x10  /* Force load timer A from latch */
#define CRA_INMODE   0x20  /* Count CNT (1) or PHI2 (0) */
#define CRA_SPMODE   0x40  /* Serial port mode */
#define CRA_TODIN    0x80  /* TOD input frequency */

/* Control register B bits */
#define CRB_START    0x01  /* Start timer B */
#define CRB_PBON     0x02  /* Timer B output on PB7 */
#define CRB_OUTMODE  0x04  /* Toggle (1) or pulse (0) */
#define CRB_RUNMODE  0x08  /* One-shot (1) or continuous (0) */
#define CRB_LOAD     0x10  /* Force load timer B from latch */
#define CRB_INMODE0  0x20  /* Timer B input mode bit 0 */
#define CRB_INMODE1  0x40  /* Timer B input mode bit 1 */
#define CRB_ALARM    0x80  /* TOD alarm/set mode */

/* ICR bits */
#define ICR_TA       0x01  /* Timer A underflow */
#define ICR_TB       0x02  /* Timer B underflow */
#define ICR_ALARM    0x04  /* TOD alarm */
#define ICR_SP       0x08  /* Serial port */
#define ICR_FLAG     0x10  /* FLAG pin */
#define ICR_IR       0x80  /* Interrupt occurred (read) / Set/clear (write) */

typedef struct {
    /* Port registers */
    uint8_t pra, prb;       /* Port A/B data */
    uint8_t ddra, ddrb;     /* Data direction registers */

    /* Timer A */
    uint16_t timer_a;       /* Current counter value */
    uint16_t latch_a;       /* Reload value */

    /* Timer B */
    uint16_t timer_b;       /* Current counter value */
    uint16_t latch_b;       /* Reload value */

    /* Control registers */
    uint8_t cra, crb;       /* Control register A/B */

    /* Interrupt control */
    uint8_t icr_mask;       /* Interrupt enable mask */
    uint8_t icr_data;       /* Interrupt flags */

    /* Interrupt output state */
    bool irq_pending;       /* IRQ/NMI line active */
} CIA;

/* Initialize CIA to power-on state */
void cia_init(CIA *cia);

/* Reset CIA */
void cia_reset(CIA *cia);

/* Read CIA register (reg = 0-15) */
uint8_t cia_read(CIA *cia, uint8_t reg);

/* Write CIA register (reg = 0-15) */
void cia_write(CIA *cia, uint8_t reg, uint8_t val);

/* Update timers based on elapsed cycles */
void cia_update(CIA *cia, int cycles);

#endif /* CIA_H */
