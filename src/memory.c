#include <stdio.h>
#include <string.h>
#include "memory.h"

void mem_init(Memory *mem) {
    memset(mem->ram, 0, MEM_SIZE);
    memset(mem->color_ram, 0, COLOR_RAM_SIZE);

    /* Initialize some C64 defaults */
    mem->ram[0x0000] = 0x2F;  /* 6510 data direction */
    mem->ram[0x0001] = 0x37;  /* 6510 I/O port - all ROMs + I/O visible */

    /* Initialize chips */
    vic_init(&mem->vic);
    cia_init(&mem->cia1);
    cia_init(&mem->cia2);

    /* ROMs not loaded by default */
    mem->basic_loaded = false;
    mem->kernal_loaded = false;
    mem->char_loaded = false;
}

uint8_t mem_read(Memory *mem, uint16_t addr) {
    uint8_t port = mem->ram[0x0001];  /* 6510 I/O port */

    /* BASIC ROM at $A000-$BFFF (bit 0 LORAM + bit 1 HIRAM both set) */
    if (addr >= 0xA000 && addr < 0xC000) {
        if (mem->basic_loaded && (port & 0x03) == 0x03) {
            return mem->basic_rom[addr - 0xA000];
        }
        return mem->ram[addr];
    }

    /* I/O or Character ROM at $D000-$DFFF */
    if (addr >= 0xD000 && addr < 0xE000) {
        /* Bit 2 CHAREN: 1=I/O visible, 0=Char ROM visible */
        if ((port & 0x04) == 0 && mem->char_loaded && (port & 0x03)) {
            /* Character ROM visible */
            return mem->char_rom[addr - 0xD000];
        }
        /* I/O area */
        /* VIC-II at $D000-$D3FF (mirrors every 64 bytes) */
        if (addr >= 0xD000 && addr < 0xD400) {
            return vic_read(&mem->vic, addr & 0x3F);
        }
        /* CIA1 at $DC00-$DCFF (mirrors every 16 bytes) */
        if (addr >= 0xDC00 && addr < 0xDD00) {
            return cia_read(&mem->cia1, addr & 0x0F);
        }
        /* CIA2 at $DD00-$DDFF (mirrors every 16 bytes) */
        if (addr >= 0xDD00 && addr < 0xDE00) {
            return cia_read(&mem->cia2, addr & 0x0F);
        }
        /* Color RAM */
        if (addr >= COLOR_RAM_START && addr < COLOR_RAM_START + COLOR_RAM_SIZE) {
            return mem->color_ram[addr - COLOR_RAM_START] | 0xF0;
        }
        return mem->ram[addr];
    }

    /* KERNAL ROM at $E000-$FFFF (bit 1 HIRAM set) */
    if (addr >= 0xE000) {
        if (mem->kernal_loaded && (port & 0x02)) {
            return mem->kernal_rom[addr - 0xE000];
        }
        return mem->ram[addr];
    }

    return mem->ram[addr];
}

void mem_write(Memory *mem, uint16_t addr, uint8_t val) {
    /* VIC-II at $D000-$D3FF (mirrors every 64 bytes) */
    if (addr >= 0xD000 && addr < 0xD400) {
        vic_write(&mem->vic, addr & 0x3F, val);
        return;
    }
    /* CIA1 at $DC00-$DCFF (mirrors every 16 bytes) */
    if (addr >= 0xDC00 && addr < 0xDD00) {
        cia_write(&mem->cia1, addr & 0x0F, val);
        return;
    }
    /* CIA2 at $DD00-$DDFF (mirrors every 16 bytes) */
    if (addr >= 0xDD00 && addr < 0xDE00) {
        cia_write(&mem->cia2, addr & 0x0F, val);
        return;
    }
    /* Color RAM */
    if (addr >= COLOR_RAM_START && addr < COLOR_RAM_START + COLOR_RAM_SIZE) {
        mem->color_ram[addr - COLOR_RAM_START] = val & 0x0F;
        return;
    }
    mem->ram[addr] = val;
}

uint16_t mem_read16(Memory *mem, uint16_t addr) {
    return mem_read(mem, addr) | (mem_read(mem, addr + 1) << 8);
}

void mem_write16(Memory *mem, uint16_t addr, uint16_t val) {
    mem_write(mem, addr, val & 0xFF);
    mem_write(mem, addr + 1, val >> 8);
}

uint16_t mem_load_prg(Memory *mem, const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return 0;

    /* Get file size */
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (size < 3) {
        fclose(f);
        return 0;
    }

    /* Read load address */
    uint8_t lo, hi;
    if (fread(&lo, 1, 1, f) != 1 || fread(&hi, 1, 1, f) != 1) {
        fclose(f);
        return 0;
    }
    uint16_t load_addr = lo | (hi << 8);

    /* Read data */
    size_t data_size = size - 2;
    if (load_addr + data_size > MEM_SIZE) {
        data_size = MEM_SIZE - load_addr;
    }

    size_t read = fread(&mem->ram[load_addr], 1, data_size, f);
    fclose(f);

    return (read > 0) ? load_addr : 0;
}

uint16_t mem_load_prg_buf(Memory *mem, const uint8_t *buf, size_t len) {
    if (len < 3) return 0;

    uint16_t load_addr = buf[0] | (buf[1] << 8);
    size_t data_size = len - 2;

    if (load_addr + data_size > MEM_SIZE) {
        data_size = MEM_SIZE - load_addr;
    }

    memcpy(&mem->ram[load_addr], buf + 2, data_size);
    return load_addr;
}

/* Load ROM file helper */
static bool load_rom_file(const char *filename, uint8_t *dest, size_t expected_size) {
    FILE *f = fopen(filename, "rb");
    if (!f) return false;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if ((size_t)size != expected_size) {
        fclose(f);
        return false;
    }

    size_t read = fread(dest, 1, expected_size, f);
    fclose(f);
    return read == expected_size;
}

bool mem_load_basic_rom(Memory *mem, const char *filename) {
    if (load_rom_file(filename, mem->basic_rom, BASIC_ROM_SIZE)) {
        mem->basic_loaded = true;
        return true;
    }
    return false;
}

bool mem_load_kernal_rom(Memory *mem, const char *filename) {
    if (load_rom_file(filename, mem->kernal_rom, KERNAL_ROM_SIZE)) {
        mem->kernal_loaded = true;
        return true;
    }
    return false;
}

bool mem_load_char_rom(Memory *mem, const char *filename) {
    if (load_rom_file(filename, mem->char_rom, CHAR_ROM_SIZE)) {
        mem->char_loaded = true;
        return true;
    }
    return false;
}
