#ifndef SYMBOLS_H
#define SYMBOLS_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_SYMBOLS 4096
#define MAX_SYMBOL_NAME 64

typedef struct {
    char name[MAX_SYMBOL_NAME];
    uint16_t addr;
} Symbol;

typedef struct {
    Symbol symbols[MAX_SYMBOLS];
    int count;
} Symbols;

void sym_init(Symbols *sym);
void sym_clear(Symbols *sym);

/* Add symbol, returns true on success */
bool sym_add(Symbols *sym, const char *name, uint16_t addr);

/* Load VICE-format symbol file (.sym): "al C:xxxx .name" */
bool sym_load(Symbols *sym, const char *filename);

/* Lookup */
const char *sym_by_addr(Symbols *sym, uint16_t addr);
bool sym_by_name(Symbols *sym, const char *name, uint16_t *addr);

/* Parse address: hex, decimal, or symbol name */
bool sym_parse_addr(Symbols *sym, const char *str, uint16_t *addr);

#endif
