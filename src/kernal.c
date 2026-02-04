#include <stdio.h>
#include <string.h>
#include "kernal.h"

/* Global kernal pointer for trap callback */
static Kernal *g_kernal = NULL;

/* PETSCII to ASCII conversion */
static const char petscii_table[256] = {
    /* 0x00-0x1F: Control characters */
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '\n', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    /* 0x20-0x3F: Punctuation and numbers */
    ' ', '!', '"', '#', '$', '%', '&', '\'',
    '(', ')', '*', '+', ',', '-', '.', '/',
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', ':', ';', '<', '=', '>', '?',
    /* 0x40-0x5F: Uppercase letters */
    '@', 'a', 'b', 'c', 'd', 'e', 'f', 'g',
    'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o',
    'p', 'q', 'r', 's', 't', 'u', 'v', 'w',
    'x', 'y', 'z', '[', '\\', ']', '^', '_',
    /* 0x60-0x7F: Graphics characters */
    '-', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
    'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z', '+', '.', '|', '.', '.',
    /* 0x80-0x9F: More control/graphics */
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '\n', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    /* 0xA0-0xBF: Graphics */
    ' ', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    /* 0xC0-0xDF: Lowercase letters */
    '-', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
    'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z', '+', '.', '|', '.', '.',
    /* 0xE0-0xFF: More graphics */
    ' ', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.'
};

/* Screen code to ASCII */
static const char screen_table[256] = {
    /* 0x00-0x1F: Letters A-Z + some graphics */
    '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
    'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z', '[', '\\', ']', '^', '_',
    /* 0x20-0x3F: Space, punctuation, numbers */
    ' ', '!', '"', '#', '$', '%', '&', '\'',
    '(', ')', '*', '+', ',', '-', '.', '/',
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', ':', ';', '<', '=', '>', '?',
    /* 0x40-0x5F: Graphics */
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    /* 0x60-0x7F: More graphics */
    ' ', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    /* 0x80-0xFF: Reverse video versions */
    '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
    'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z', '[', '\\', ']', '^', '_',
    ' ', '!', '"', '#', '$', '%', '&', '\'',
    '(', ')', '*', '+', ',', '-', '.', '/',
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', ':', ';', '<', '=', '>', '?',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    ' ', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.',
    '.', '.', '.', '.', '.', '.', '.', '.'
};

char petscii_to_ascii(uint8_t c) {
    return petscii_table[c];
}

char screen_to_ascii(uint8_t c) {
    return screen_table[c];
}

void kernal_init(Kernal *k, Memory *mem) {
    k->mem = mem;
    kernal_reset(k);
}

void kernal_reset(Kernal *k) {
    k->output_len = 0;
    k->output[0] = '\0';
    k->input_pos = 0;
    k->input_len = 0;
    k->echo_output = false;
    k->filename[0] = '\0';
    k->filename_len = 0;
    k->current_device = 8;  /* Default to disk */
    k->secondary_addr = 0;
    k->status = 0;
}

void kernal_set_global(Kernal *k) {
    g_kernal = k;
}

Kernal *kernal_get_global(void) {
    return g_kernal;
}

void kernal_inject_input(Kernal *k, const char *str) {
    k->input_len = 0;
    k->input_pos = 0;
    while (*str && k->input_len < INPUT_BUF_SIZE - 1) {
        k->input[k->input_len++] = *str++;
    }
}

const char *kernal_get_output(Kernal *k) {
    return k->output;
}

void kernal_clear_output(Kernal *k) {
    k->output_len = 0;
    k->output[0] = '\0';
}

/* Append character to output buffer */
static void output_char(Kernal *k, char c) {
    if (k->output_len < OUTPUT_BUF_SIZE - 1) {
        k->output[k->output_len++] = c;
        k->output[k->output_len] = '\0';
    }
    if (k->echo_output) {
        putchar(c);
        fflush(stdout);
    }
}

/* KERNAL trap handler */
bool kernal_trap(CPU *cpu, uint16_t addr) {
    Kernal *k = g_kernal;
    if (!k) return false;

    switch (addr) {
        case KERNAL_CHROUT: {
            /* Output character in A */
            char c = petscii_to_ascii(cpu->a);
            output_char(k, c);
            /* Simulate RTS */
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_GETIN: {
            /* Get character from keyboard buffer */
            if (k->input_pos < k->input_len) {
                cpu->a = k->input[k->input_pos++];
            } else {
                cpu->a = 0;
            }
            cpu_set_flag(cpu, FLAG_C, false);
            /* Simulate RTS */
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_CHRIN: {
            /* Similar to GETIN */
            if (k->input_pos < k->input_len) {
                cpu->a = k->input[k->input_pos++];
            } else {
                cpu->a = 0x0D; /* Return CR at end */
            }
            cpu_set_flag(cpu, FLAG_C, false);
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_PLOT: {
            /* Get/set cursor position */
            if (cpu_flag(cpu, FLAG_C)) {
                /* Read: return cursor pos */
                cpu->x = 0;  /* Column */
                cpu->y = 0;  /* Row */
            }
            /* Write: just ignore */
            cpu_set_flag(cpu, FLAG_C, false);
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_SETLFS: {
            /* Set file parameters */
            k->current_device = cpu->x;
            k->secondary_addr = cpu->y;
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_SETNAM: {
            /* Set filename: A=length, X/Y=address of filename */
            uint8_t len = cpu->a;
            uint16_t addr = cpu->x | (cpu->y << 8);

            /* Read filename from memory and convert PETSCII to ASCII */
            for (int i = 0; i < len && i < 255; i++) {
                uint8_t c = mem_read(k->mem, addr + i);
                k->filename[i] = petscii_to_ascii(c);
            }
            k->filename[len] = '\0';
            k->filename_len = len;

            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_OPEN:
        case KERNAL_CLOSE:
        case KERNAL_CHKIN:
        case KERNAL_CHKOUT:
        case KERNAL_CLRCHN:
        case KERNAL_CLALL: {
            /* Stub: just return success */
            cpu_set_flag(cpu, FLAG_C, false);
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_READST: {
            /* Return status byte */
            cpu->a = k->status;
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_STOP: {
            /* Check STOP key - always return "not pressed" */
            cpu_set_flag(cpu, FLAG_Z, false);
            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_LOAD: {
            /* LOAD: A=0 use file address, A=1 use X/Y as address
             * X/Y = load address (if A=1)
             * Returns: X/Y = end address+1, A=error code, C=error flag */
            uint8_t mode = cpu->a;
            uint16_t load_addr = cpu->x | (cpu->y << 8);

            /* Check for filename */
            if (k->filename_len == 0) {
                cpu_set_flag(cpu, FLAG_C, true);
                cpu->a = 8;  /* Missing filename */
                k->status = 8;
                cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
                cpu->sp += 2;
                return true;
            }

            /* Open file */
            FILE *f = fopen(k->filename, "rb");
            if (!f) {
                cpu_set_flag(cpu, FLAG_C, true);
                cpu->a = 4;  /* File not found */
                k->status = 4;
                cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
                cpu->sp += 2;
                return true;
            }

            /* Read load address from file (PRG header) */
            uint8_t lo, hi;
            if (fread(&lo, 1, 1, f) != 1 || fread(&hi, 1, 1, f) != 1) {
                fclose(f);
                cpu_set_flag(cpu, FLAG_C, true);
                cpu->a = 4;
                k->status = 4;
                cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
                cpu->sp += 2;
                return true;
            }

            /* Use file's load address if mode=0 */
            if (mode == 0) {
                load_addr = lo | (hi << 8);
            }

            /* Read file data into memory */
            uint16_t addr = load_addr;
            int c;
            while ((c = fgetc(f)) != EOF && addr < 0xFFFF) {
                mem_write(k->mem, addr++, (uint8_t)c);
            }
            fclose(f);

            /* Return end address in X/Y */
            cpu->x = addr & 0xFF;
            cpu->y = (addr >> 8) & 0xFF;
            cpu_set_flag(cpu, FLAG_C, false);
            cpu->a = 0;
            k->status = 0;

            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        case KERNAL_SAVE: {
            /* SAVE: A=zero page pointer to start address
             * X/Y = end address+1
             * Returns: A=error code, C=error flag */
            uint8_t zp_ptr = cpu->a;
            uint16_t start_addr = mem_read(k->mem, zp_ptr) |
                                  (mem_read(k->mem, zp_ptr + 1) << 8);
            uint16_t end_addr = cpu->x | (cpu->y << 8);

            /* Check for filename */
            if (k->filename_len == 0) {
                cpu_set_flag(cpu, FLAG_C, true);
                cpu->a = 8;  /* Missing filename */
                k->status = 8;
                cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
                cpu->sp += 2;
                return true;
            }

            /* Validate addresses */
            if (end_addr <= start_addr) {
                cpu_set_flag(cpu, FLAG_C, true);
                cpu->a = 0;
                k->status = 0;
                cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
                cpu->sp += 2;
                return true;
            }

            /* Open file for writing */
            FILE *f = fopen(k->filename, "wb");
            if (!f) {
                cpu_set_flag(cpu, FLAG_C, true);
                cpu->a = 5;  /* Device not present */
                k->status = 5;
                cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                          (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
                cpu->sp += 2;
                return true;
            }

            /* Write PRG header (load address) */
            fputc(start_addr & 0xFF, f);
            fputc((start_addr >> 8) & 0xFF, f);

            /* Write memory contents */
            for (uint16_t addr = start_addr; addr < end_addr; addr++) {
                fputc(mem_read(k->mem, addr), f);
            }
            fclose(f);

            cpu_set_flag(cpu, FLAG_C, false);
            cpu->a = 0;
            k->status = 0;

            cpu->pc = (mem_read(cpu->mem, 0x0100 + cpu->sp + 1) |
                      (mem_read(cpu->mem, 0x0100 + cpu->sp + 2) << 8)) + 1;
            cpu->sp += 2;
            return true;
        }

        default:
            return false;
    }
}
