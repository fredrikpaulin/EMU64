#ifndef CLI_H
#define CLI_H

#include <stdint.h>
#include <stdbool.h>
#include "cpu.h"
#include "memory.h"
#include "debugger.h"
#include "symbols.h"
#include "kernal.h"

#define MAX_VARIABLES 64
#define MAX_VAR_NAME 32
#define MAX_VAR_VALUE 256

typedef struct {
    char name[MAX_VAR_NAME];
    char value[MAX_VAR_VALUE];
} Variable;

typedef struct {
    CPU *cpu;
    Memory *mem;
    Debugger *dbg;
    Symbols *symbols;
    Kernal *kernal;

    /* Script variables */
    Variable variables[MAX_VARIABLES];
    int num_variables;

    /* Output mode */
    bool json_mode;

    /* State */
    bool quit;
    char *prg_file;
} CLI;

void cli_init(CLI *cli, CPU *cpu, Memory *mem, Debugger *dbg,
              Symbols *symbols, Kernal *kernal);

/* Run interactive REPL */
void cli_repl(CLI *cli);

/* Execute single command, returns true if quit */
bool cli_exec(CLI *cli, const char *cmd);

/* Execute batch file */
bool cli_exec_file(CLI *cli, const char *filename);

/* Variable access */
void cli_set_var(CLI *cli, const char *name, const char *value);
const char *cli_get_var(CLI *cli, const char *name);

#endif
