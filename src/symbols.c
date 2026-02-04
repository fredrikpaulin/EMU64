#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "symbols.h"

void sym_init(Symbols *sym) {
    sym->count = 0;
}

void sym_clear(Symbols *sym) {
    sym->count = 0;
}

bool sym_add(Symbols *sym, const char *name, uint16_t addr) {
    if (sym->count >= MAX_SYMBOLS) return false;

    /* Skip leading dot if present */
    if (name[0] == '.') name++;

    strncpy(sym->symbols[sym->count].name, name, MAX_SYMBOL_NAME - 1);
    sym->symbols[sym->count].name[MAX_SYMBOL_NAME - 1] = '\0';
    sym->symbols[sym->count].addr = addr;
    sym->count++;
    return true;
}

bool sym_load(Symbols *sym, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return false;

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        /* VICE format: "al C:xxxx .name" or "al C:xxxx name" */
        if (strncmp(line, "al ", 3) != 0) continue;

        char *p = line + 3;

        /* Skip whitespace */
        while (*p && isspace(*p)) p++;

        /* Check for C: prefix */
        if (p[0] != 'C' && p[0] != 'c') continue;
        if (p[1] != ':') continue;
        p += 2;

        /* Parse hex address */
        char *endp;
        unsigned long addr = strtoul(p, &endp, 16);
        if (endp == p) continue;
        p = endp;

        /* Skip whitespace */
        while (*p && isspace(*p)) p++;

        /* Get name (may start with .) */
        char name[MAX_SYMBOL_NAME];
        int i = 0;
        while (*p && !isspace(*p) && i < MAX_SYMBOL_NAME - 1) {
            name[i++] = *p++;
        }
        name[i] = '\0';

        if (i > 0) {
            sym_add(sym, name, (uint16_t)addr);
        }
    }

    fclose(f);
    return true;
}

const char *sym_by_addr(Symbols *sym, uint16_t addr) {
    for (int i = 0; i < sym->count; i++) {
        if (sym->symbols[i].addr == addr) {
            return sym->symbols[i].name;
        }
    }
    return NULL;
}

bool sym_by_name(Symbols *sym, const char *name, uint16_t *addr) {
    /* Skip leading dot */
    if (name[0] == '.') name++;

    for (int i = 0; i < sym->count; i++) {
        if (strcasecmp(sym->symbols[i].name, name) == 0) {
            *addr = sym->symbols[i].addr;
            return true;
        }
    }
    return false;
}

bool sym_parse_addr(Symbols *sym, const char *str, uint16_t *addr) {
    /* Skip whitespace */
    while (*str && isspace(*str)) str++;

    /* Hex with $ prefix */
    if (str[0] == '$') {
        char *endp;
        unsigned long val = strtoul(str + 1, &endp, 16);
        if (endp > str + 1) {
            *addr = (uint16_t)val;
            return true;
        }
        return false;
    }

    /* Hex with 0x prefix */
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X')) {
        char *endp;
        unsigned long val = strtoul(str + 2, &endp, 16);
        if (endp > str + 2) {
            *addr = (uint16_t)val;
            return true;
        }
        return false;
    }

    /* Decimal number */
    if (isdigit(str[0])) {
        char *endp;
        unsigned long val = strtoul(str, &endp, 10);
        if (endp > str) {
            *addr = (uint16_t)val;
            return true;
        }
        return false;
    }

    /* Symbol name */
    if (sym && sym_by_name(sym, str, addr)) {
        return true;
    }

    return false;
}
