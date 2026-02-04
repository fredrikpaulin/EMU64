#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "emu64.h"

static void print_usage(void) {
    printf("EMU64 - Headless Commodore 64 Emulator v%s\n", EMU64_VERSION);
    printf("Usage: emu64 [options] [file.prg]\n\n");
    printf("Options:\n");
    printf("  -e <cmd>     Execute command and exit\n");
    printf("  -b <file>    Execute batch file\n");
    printf("  -s <file>    Load symbol file\n");
    printf("  -j, --json   JSON output mode\n");
    printf("  --basic <file>   Load BASIC ROM (8KB)\n");
    printf("  --kernal <file>  Load KERNAL ROM (8KB)\n");
    printf("  --chargen <file> Load character ROM (4KB)\n");
    printf("  -h, --help   Show this help\n");
    printf("  -v, --version  Show version\n");
}

static void print_version(void) {
    printf("EMU64 v%s\n", EMU64_VERSION);
}

int main(int argc, char **argv) {
    Memory mem;
    CPU cpu;
    Symbols symbols;
    Debugger dbg;
    Kernal kernal;
    CLI cli;

    /* Initialize components */
    mem_init(&mem);
    cpu_init(&cpu, &mem);
    sym_init(&symbols);
    dbg_init(&dbg, &cpu, &symbols);
    kernal_init(&kernal, &mem);
    kernal_set_global(&kernal);
    cpu_set_kernal_trap(&cpu, kernal_trap);
    cli_init(&cli, &cpu, &mem, &dbg, &symbols, &kernal);

    /* Parse arguments */
    const char *prg_file = NULL;
    const char *sym_file = NULL;
    const char *batch_file = NULL;
    const char *exec_cmd = NULL;
    const char *basic_rom = NULL;
    const char *kernal_rom = NULL;
    const char *char_rom = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage();
            return 0;
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        } else if (strcmp(argv[i], "-j") == 0 || strcmp(argv[i], "--json") == 0) {
            cli.json_mode = true;
        } else if (strcmp(argv[i], "-e") == 0 && i + 1 < argc) {
            exec_cmd = argv[++i];
        } else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) {
            batch_file = argv[++i];
        } else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            sym_file = argv[++i];
        } else if (strcmp(argv[i], "--basic") == 0 && i + 1 < argc) {
            basic_rom = argv[++i];
        } else if (strcmp(argv[i], "--kernal") == 0 && i + 1 < argc) {
            kernal_rom = argv[++i];
        } else if (strcmp(argv[i], "--chargen") == 0 && i + 1 < argc) {
            char_rom = argv[++i];
        } else if (argv[i][0] != '-') {
            prg_file = argv[i];
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    /* Load ROMs if specified */
    if (basic_rom) {
        if (!mem_load_basic_rom(&mem, basic_rom)) {
            fprintf(stderr, "Failed to load BASIC ROM: %s\n", basic_rom);
            return 1;
        }
    }
    if (kernal_rom) {
        if (!mem_load_kernal_rom(&mem, kernal_rom)) {
            fprintf(stderr, "Failed to load KERNAL ROM: %s\n", kernal_rom);
            return 1;
        }
    }
    if (char_rom) {
        if (!mem_load_char_rom(&mem, char_rom)) {
            fprintf(stderr, "Failed to load character ROM: %s\n", char_rom);
            return 1;
        }
    }

    /* Load PRG if specified */
    if (prg_file) {
        uint16_t addr = mem_load_prg(&mem, prg_file);
        if (addr == 0) {
            fprintf(stderr, "Failed to load: %s\n", prg_file);
            return 1;
        }
        cpu.pc = addr;

        /* Auto-load symbols */
        char auto_sym[256];
        strncpy(auto_sym, prg_file, sizeof(auto_sym) - 5);
        char *dot = strrchr(auto_sym, '.');
        if (dot) {
            strcpy(dot, ".sym");
            sym_load(&symbols, auto_sym);
        }
    }

    /* Load explicit symbol file */
    if (sym_file) {
        if (!sym_load(&symbols, sym_file)) {
            fprintf(stderr, "Failed to load symbols: %s\n", sym_file);
        }
    }

    /* Execute batch file */
    if (batch_file) {
        if (!cli_exec_file(&cli, batch_file)) {
            /* Continue to REPL unless quit */
        }
        if (cli.quit) return 0;
    }

    /* Execute single command */
    if (exec_cmd) {
        cli_exec(&cli, exec_cmd);
        return 0;
    }

    /* Interactive mode */
    if (!batch_file && !exec_cmd) {
        if (!cli.json_mode) {
            printf("EMU64 v%s - Type 'help' for commands\n", EMU64_VERSION);
        }
        cli_repl(&cli);
    }

    return 0;
}
