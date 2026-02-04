#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdbool.h>
#include "vic.h"
#include "cia.h"

#define MEM_SIZE 0x10000
#define COLOR_RAM_START 0xD800
#define COLOR_RAM_SIZE 0x0400
#define IO_START 0xD000
#define IO_END 0xE000
#define SCREEN_RAM 0x0400

/* ROM sizes */
#define BASIC_ROM_SIZE  0x2000  /* 8KB: $A000-$BFFF */
#define KERNAL_ROM_SIZE 0x2000  /* 8KB: $E000-$FFFF */
#define CHAR_ROM_SIZE   0x1000  /* 4KB: $D000-$DFFF */

typedef struct {
    uint8_t ram[MEM_SIZE];
    uint8_t color_ram[COLOR_RAM_SIZE];
    VIC vic;    /* VIC-II at $D000-$D3FF */
    CIA cia1;   /* CIA1 at $DC00-$DCFF */
    CIA cia2;   /* CIA2 at $DD00-$DDFF */

    /* Optional ROMs */
    uint8_t basic_rom[BASIC_ROM_SIZE];
    uint8_t kernal_rom[KERNAL_ROM_SIZE];
    uint8_t char_rom[CHAR_ROM_SIZE];
    bool basic_loaded;
    bool kernal_loaded;
    bool char_loaded;
} Memory;

void mem_init(Memory *mem);
uint8_t mem_read(Memory *mem, uint16_t addr);
void mem_write(Memory *mem, uint16_t addr, uint8_t val);
uint16_t mem_read16(Memory *mem, uint16_t addr);
void mem_write16(Memory *mem, uint16_t addr, uint16_t val);

/* Load PRG file, returns load address or 0 on error */
uint16_t mem_load_prg(Memory *mem, const char *filename);
uint16_t mem_load_prg_buf(Memory *mem, const uint8_t *buf, size_t len);

/* Load ROM files (8KB BASIC, 8KB KERNAL, 4KB CHARGEN) */
bool mem_load_basic_rom(Memory *mem, const char *filename);
bool mem_load_kernal_rom(Memory *mem, const char *filename);
bool mem_load_char_rom(Memory *mem, const char *filename);

#endif
