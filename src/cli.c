#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "cli.h"

void cli_init(CLI *cli, CPU *cpu, Memory *mem, Debugger *dbg,
              Symbols *symbols, Kernal *kernal) {
    cli->cpu = cpu;
    cli->mem = mem;
    cli->dbg = dbg;
    cli->symbols = symbols;
    cli->kernal = kernal;
    cli->num_variables = 0;
    cli->json_mode = false;
    cli->quit = false;
    cli->prg_file = NULL;
}

void cli_set_var(CLI *cli, const char *name, const char *value) {
    /* Check if exists */
    for (int i = 0; i < cli->num_variables; i++) {
        if (strcmp(cli->variables[i].name, name) == 0) {
            strncpy(cli->variables[i].value, value, MAX_VAR_VALUE - 1);
            cli->variables[i].value[MAX_VAR_VALUE - 1] = '\0';
            return;
        }
    }

    /* Add new */
    if (cli->num_variables < MAX_VARIABLES) {
        strncpy(cli->variables[cli->num_variables].name, name, MAX_VAR_NAME - 1);
        cli->variables[cli->num_variables].name[MAX_VAR_NAME - 1] = '\0';
        strncpy(cli->variables[cli->num_variables].value, value, MAX_VAR_VALUE - 1);
        cli->variables[cli->num_variables].value[MAX_VAR_VALUE - 1] = '\0';
        cli->num_variables++;
    }
}

const char *cli_get_var(CLI *cli, const char *name) {
    for (int i = 0; i < cli->num_variables; i++) {
        if (strcmp(cli->variables[i].name, name) == 0) {
            return cli->variables[i].value;
        }
    }
    return NULL;
}

/* Skip whitespace */
static const char *skip_ws(const char *s) {
    while (*s && isspace(*s)) s++;
    return s;
}

/* Get next token (space-delimited) */
static const char *next_token(const char *s, char *buf, size_t bufsize) {
    s = skip_ws(s);
    size_t i = 0;
    while (*s && !isspace(*s) && i < bufsize - 1) {
        buf[i++] = *s++;
    }
    buf[i] = '\0';
    return s;
}

/* Output helpers */
static void json_out(CLI *cli, const char *key, const char *value) {
    if (cli->json_mode) {
        printf("{\"%s\": \"%s\"}\n", key, value);
    } else {
        printf("%s\n", value);
    }
}

static void json_out_num(CLI *cli, const char *key, long value) {
    if (cli->json_mode) {
        printf("{\"%s\": %ld}\n", key, value);
    } else {
        printf("%ld\n", value);
    }
}

static void json_error(CLI *cli, const char *msg) {
    if (cli->json_mode) {
        printf("{\"error\": \"%s\"}\n", msg);
    } else {
        printf("Error: %s\n", msg);
    }
}

/* Command handlers */
static void cmd_help(CLI *cli) {
    if (cli->json_mode) {
        printf("{\"commands\": [\"help\", \"load\", \"run\", \"step\", \"next\", \"finish\", "
               "\"regs\", \"disasm\", \"mem\", \"break\", \"watch\", \"sym\", "
               "\"set\", \"assert\", \"output\", \"reset\", \"quit\"]}\n");
    } else {
        printf("Commands:\n");
        printf("  load <file.prg>      Load PRG file\n");
        printf("  run [addr]           Run from address (default: load addr)\n");
        printf("  step [n]             Single step n instructions\n");
        printf("  next                 Step over (skip JSR)\n");
        printf("  finish               Run until RTS\n");
        printf("  regs                 Show registers\n");
        printf("  disasm [addr] [n]    Disassemble n instructions\n");
        printf("  mem <addr> [n]       Show memory\n");
        printf("  break <addr>         Set breakpoint\n");
        printf("  break clear          Clear all breakpoints\n");
        printf("  watch <addr> [r|w]   Set watchpoint\n");
        printf("  sym [file]           Load/show symbols\n");
        printf("  set <var> <val>      Set variable\n");
        printf("  assert <expr>        Assert condition\n");
        printf("  output               Show KERNAL output\n");
        printf("  input <text>         Inject keyboard input\n");
        printf("  reset                Reset CPU\n");
        printf("  quit                 Exit\n");
    }
}

static void cmd_load(CLI *cli, const char *args) {
    char filename[256];
    next_token(args, filename, sizeof(filename));

    if (filename[0] == '\0') {
        json_error(cli, "Usage: load <file.prg>");
        return;
    }

    uint16_t addr = mem_load_prg(cli->mem, filename);
    if (addr == 0) {
        json_error(cli, "Failed to load file");
        return;
    }

    cli->cpu->pc = addr;

    /* Auto-load symbols */
    char symfile[260];
    strncpy(symfile, filename, sizeof(symfile) - 5);
    char *dot = strrchr(symfile, '.');
    if (dot) {
        strcpy(dot, ".sym");
        sym_load(cli->symbols, symfile);
    }

    if (cli->json_mode) {
        printf("{\"loaded\": \"$%04X\"}\n", addr);
    } else {
        printf("Loaded at $%04X\n", addr);
    }
}

static void cmd_run(CLI *cli, const char *args) {
    char addr_str[32];
    args = next_token(args, addr_str, sizeof(addr_str));

    if (addr_str[0] != '\0') {
        uint16_t addr;
        if (!sym_parse_addr(cli->symbols, addr_str, &addr)) {
            json_error(cli, "Invalid address");
            return;
        }
        cli->cpu->pc = addr;
    }

    dbg_run(cli->dbg);

    char buf[128];
    const char *reason;
    switch (cli->cpu->stop_reason) {
        case STOP_BRK: reason = "BRK"; break;
        case STOP_BREAKPOINT: reason = "Breakpoint"; break;
        case STOP_WATCHPOINT: reason = "Watchpoint"; break;
        case STOP_FINISH: reason = "Finish"; break;
        default: reason = "Unknown"; break;
    }

    if (cli->json_mode) {
        printf("{\"stopped\": \"%s\", \"pc\": \"$%04X\"}\n",
               reason, cli->cpu->pc);
    } else {
        printf("Stopped: %s at $%04X\n", reason, cli->cpu->pc);
        dbg_print_regs(cli->dbg, buf, sizeof(buf));
        printf("%s\n", buf);
    }
}

static void cmd_step(CLI *cli, const char *args) {
    char count_str[32];
    next_token(args, count_str, sizeof(count_str));

    int count = 1;
    if (count_str[0] != '\0') {
        count = atoi(count_str);
        if (count < 1) count = 1;
    }

    for (int i = 0; i < count; i++) {
        dbg_step(cli->dbg);
        if (cli->cpu->stop_reason != STOP_NONE) break;
    }

    char buf[128];
    dbg_print_regs(cli->dbg, buf, sizeof(buf));
    if (cli->json_mode) {
        printf("{\"pc\": \"$%04X\"}\n", cli->cpu->pc);
    } else {
        printf("%s\n", buf);
        char disasm[64];
        cpu_disasm(cli->mem, cli->cpu->pc, disasm, sizeof(disasm));
        printf("  %04X  %s\n", cli->cpu->pc, disasm);
    }
}

static void cmd_next(CLI *cli) {
    dbg_step_over(cli->dbg);

    char buf[128];
    dbg_print_regs(cli->dbg, buf, sizeof(buf));
    if (cli->json_mode) {
        printf("{\"pc\": \"$%04X\"}\n", cli->cpu->pc);
    } else {
        printf("%s\n", buf);
    }
}

static void cmd_finish(CLI *cli) {
    dbg_finish(cli->dbg);

    char buf[128];
    dbg_print_regs(cli->dbg, buf, sizeof(buf));
    if (cli->json_mode) {
        printf("{\"pc\": \"$%04X\"}\n", cli->cpu->pc);
    } else {
        printf("%s\n", buf);
    }
}

static void cmd_regs(CLI *cli) {
    char buf[128];
    dbg_print_regs(cli->dbg, buf, sizeof(buf));
    if (cli->json_mode) {
        printf("{\"pc\": \"$%04X\", \"a\": \"$%02X\", \"x\": \"$%02X\", "
               "\"y\": \"$%02X\", \"sp\": \"$%02X\", \"p\": \"$%02X\"}\n",
               cli->cpu->pc, cli->cpu->a, cli->cpu->x,
               cli->cpu->y, cli->cpu->sp, cli->cpu->p);
    } else {
        printf("%s\n", buf);
    }
}

static void cmd_disasm(CLI *cli, const char *args) {
    char addr_str[32], count_str[32];
    args = next_token(args, addr_str, sizeof(addr_str));
    args = next_token(args, count_str, sizeof(count_str));

    uint16_t addr = cli->cpu->pc;
    if (addr_str[0] != '\0') {
        if (!sym_parse_addr(cli->symbols, addr_str, &addr)) {
            json_error(cli, "Invalid address");
            return;
        }
    }

    int count = 10;
    if (count_str[0] != '\0') {
        count = atoi(count_str);
        if (count < 1) count = 1;
        if (count > 100) count = 100;
    }

    char buf[4096];
    dbg_print_disasm(cli->dbg, addr, count, buf, sizeof(buf));
    printf("%s", buf);
}

static void cmd_mem(CLI *cli, const char *args) {
    char addr_str[32], count_str[32];
    args = next_token(args, addr_str, sizeof(addr_str));
    args = next_token(args, count_str, sizeof(count_str));

    if (addr_str[0] == '\0') {
        json_error(cli, "Usage: mem <addr> [count]");
        return;
    }

    uint16_t addr;
    if (!sym_parse_addr(cli->symbols, addr_str, &addr)) {
        json_error(cli, "Invalid address");
        return;
    }

    int count = 64;
    if (count_str[0] != '\0') {
        count = atoi(count_str);
        if (count < 1) count = 1;
        if (count > 256) count = 256;
    }

    char buf[4096];
    dbg_print_mem(cli->dbg, addr, count, buf, sizeof(buf));
    printf("%s", buf);
}

static void cmd_break(CLI *cli, const char *args) {
    char addr_str[32];
    next_token(args, addr_str, sizeof(addr_str));

    if (addr_str[0] == '\0' || strcmp(addr_str, "list") == 0) {
        /* List breakpoints */
        if (cli->dbg->num_breakpoints == 0) {
            printf("No breakpoints\n");
        } else {
            for (int i = 0; i < cli->dbg->num_breakpoints; i++) {
                const char *sym = sym_by_addr(cli->symbols, cli->dbg->breakpoints[i].addr);
                if (sym) {
                    printf("%d: $%04X (%s)\n", i, cli->dbg->breakpoints[i].addr, sym);
                } else {
                    printf("%d: $%04X\n", i, cli->dbg->breakpoints[i].addr);
                }
            }
        }
        return;
    }

    if (strcmp(addr_str, "clear") == 0) {
        dbg_clear_breakpoints(cli->dbg);
        json_out(cli, "status", "Breakpoints cleared");
        return;
    }

    uint16_t addr;
    if (!sym_parse_addr(cli->symbols, addr_str, &addr)) {
        json_error(cli, "Invalid address");
        return;
    }

    int idx = dbg_add_breakpoint(cli->dbg, addr);
    if (idx < 0) {
        json_error(cli, "Too many breakpoints");
    } else {
        if (cli->json_mode) {
            printf("{\"breakpoint\": %d, \"addr\": \"$%04X\"}\n", idx, addr);
        } else {
            printf("Breakpoint %d at $%04X\n", idx, addr);
        }
    }
}

static void cmd_watch(CLI *cli, const char *args) {
    char addr_str[32], type_str[32];
    args = next_token(args, addr_str, sizeof(addr_str));
    args = next_token(args, type_str, sizeof(type_str));

    if (addr_str[0] == '\0') {
        json_error(cli, "Usage: watch <addr> [r|w|rw]");
        return;
    }

    uint16_t addr;
    if (!sym_parse_addr(cli->symbols, addr_str, &addr)) {
        json_error(cli, "Invalid address");
        return;
    }

    WatchType type = WATCH_BOTH;
    if (type_str[0] == 'r' && type_str[1] == '\0') type = WATCH_READ;
    else if (type_str[0] == 'w' && type_str[1] == '\0') type = WATCH_WRITE;

    int idx = dbg_add_watchpoint(cli->dbg, addr, type);
    if (idx < 0) {
        json_error(cli, "Too many watchpoints");
    } else {
        if (cli->json_mode) {
            printf("{\"watchpoint\": %d, \"addr\": \"$%04X\"}\n", idx, addr);
        } else {
            printf("Watchpoint %d at $%04X\n", idx, addr);
        }
    }
}

static void cmd_sym(CLI *cli, const char *args) {
    char filename[256];
    next_token(args, filename, sizeof(filename));

    if (filename[0] != '\0') {
        if (!sym_load(cli->symbols, filename)) {
            json_error(cli, "Failed to load symbol file");
            return;
        }
        if (cli->json_mode) {
            printf("{\"symbols\": %d}\n", cli->symbols->count);
        } else {
            printf("Loaded %d symbols\n", cli->symbols->count);
        }
    } else {
        /* List symbols */
        for (int i = 0; i < cli->symbols->count; i++) {
            printf("$%04X  %s\n",
                   cli->symbols->symbols[i].addr,
                   cli->symbols->symbols[i].name);
        }
    }
}

static void cmd_set(CLI *cli, const char *args) {
    char name[MAX_VAR_NAME], value[MAX_VAR_VALUE];
    args = next_token(args, name, sizeof(name));
    args = skip_ws(args);

    if (name[0] == '\0') {
        json_error(cli, "Usage: set <name> <value>");
        return;
    }

    /* Rest of line is value */
    strncpy(value, args, sizeof(value) - 1);
    value[sizeof(value) - 1] = '\0';

    /* Trim trailing whitespace */
    char *end = value + strlen(value) - 1;
    while (end > value && isspace(*end)) *end-- = '\0';

    cli_set_var(cli, name, value);
    json_out(cli, "set", name);
}

static void cmd_assert(CLI *cli, const char *args) {
    /* Parse: assert reg <name> == <value>
     *    or: assert mem <addr> == <value>
     */
    char type[32], what[32], op[32], val_str[32];
    args = next_token(args, type, sizeof(type));
    args = next_token(args, what, sizeof(what));
    args = next_token(args, op, sizeof(op));
    args = next_token(args, val_str, sizeof(val_str));

    if (strcmp(op, "==") != 0 && strcmp(op, "!=") != 0) {
        json_error(cli, "Usage: assert reg|mem <what> ==|!= <value>");
        return;
    }

    uint16_t expected;
    if (!sym_parse_addr(cli->symbols, val_str, &expected)) {
        json_error(cli, "Invalid value");
        return;
    }

    uint16_t actual = 0;
    bool valid = true;

    if (strcmp(type, "reg") == 0) {
        if (strcasecmp(what, "a") == 0) actual = cli->cpu->a;
        else if (strcasecmp(what, "x") == 0) actual = cli->cpu->x;
        else if (strcasecmp(what, "y") == 0) actual = cli->cpu->y;
        else if (strcasecmp(what, "sp") == 0) actual = cli->cpu->sp;
        else if (strcasecmp(what, "pc") == 0) actual = cli->cpu->pc;
        else if (strcasecmp(what, "p") == 0) actual = cli->cpu->p;
        else valid = false;
    } else if (strcmp(type, "mem") == 0) {
        uint16_t addr;
        if (sym_parse_addr(cli->symbols, what, &addr)) {
            actual = mem_read(cli->mem, addr);
        } else {
            valid = false;
        }
    } else {
        valid = false;
    }

    if (!valid) {
        json_error(cli, "Invalid assertion target");
        return;
    }

    bool pass = (strcmp(op, "==") == 0) ? (actual == expected) : (actual != expected);

    if (pass) {
        json_out(cli, "assert", "PASS");
    } else {
        if (cli->json_mode) {
            printf("{\"assert\": \"FAIL\", \"expected\": %d, \"actual\": %d}\n",
                   expected, actual);
        } else {
            printf("ASSERT FAILED: %s %s %s %s\n", type, what, op, val_str);
            printf("  Expected: %d, Got: %d\n", expected, actual);
        }
    }
}

static void cmd_output(CLI *cli) {
    const char *out = kernal_get_output(cli->kernal);
    if (cli->json_mode) {
        printf("{\"output\": \"");
        for (const char *p = out; *p; p++) {
            if (*p == '"') printf("\\\"");
            else if (*p == '\\') printf("\\\\");
            else if (*p == '\n') printf("\\n");
            else putchar(*p);
        }
        printf("\"}\n");
    } else {
        printf("%s\n", out);
    }
}

static void cmd_input(CLI *cli, const char *args) {
    args = skip_ws(args);
    kernal_inject_input(cli->kernal, args);
    json_out(cli, "status", "Input queued");
}

static void cmd_reset(CLI *cli) {
    cpu_reset(cli->cpu);
    kernal_reset(cli->kernal);
    json_out(cli, "status", "Reset");
}

bool cli_exec(CLI *cli, const char *cmd) {
    char command[32];
    const char *args = next_token(cmd, command, sizeof(command));

    if (command[0] == '\0' || command[0] == '#') {
        return false; /* Empty or comment */
    }

    if (strcmp(command, "help") == 0 || strcmp(command, "?") == 0) {
        cmd_help(cli);
    } else if (strcmp(command, "load") == 0 || strcmp(command, "l") == 0) {
        cmd_load(cli, args);
    } else if (strcmp(command, "run") == 0 || strcmp(command, "r") == 0) {
        cmd_run(cli, args);
    } else if (strcmp(command, "step") == 0 || strcmp(command, "s") == 0) {
        cmd_step(cli, args);
    } else if (strcmp(command, "next") == 0 || strcmp(command, "n") == 0) {
        cmd_next(cli);
    } else if (strcmp(command, "finish") == 0 || strcmp(command, "f") == 0) {
        cmd_finish(cli);
    } else if (strcmp(command, "regs") == 0) {
        cmd_regs(cli);
    } else if (strcmp(command, "disasm") == 0 || strcmp(command, "d") == 0) {
        cmd_disasm(cli, args);
    } else if (strcmp(command, "mem") == 0 || strcmp(command, "m") == 0) {
        cmd_mem(cli, args);
    } else if (strcmp(command, "break") == 0 || strcmp(command, "b") == 0) {
        cmd_break(cli, args);
    } else if (strcmp(command, "watch") == 0 || strcmp(command, "w") == 0) {
        cmd_watch(cli, args);
    } else if (strcmp(command, "sym") == 0) {
        cmd_sym(cli, args);
    } else if (strcmp(command, "set") == 0) {
        cmd_set(cli, args);
    } else if (strcmp(command, "assert") == 0) {
        cmd_assert(cli, args);
    } else if (strcmp(command, "output") == 0 || strcmp(command, "o") == 0) {
        cmd_output(cli);
    } else if (strcmp(command, "input") == 0 || strcmp(command, "i") == 0) {
        cmd_input(cli, args);
    } else if (strcmp(command, "reset") == 0) {
        cmd_reset(cli);
    } else if (strcmp(command, "quit") == 0 || strcmp(command, "q") == 0) {
        cli->quit = true;
        return true;
    } else {
        json_error(cli, "Unknown command");
    }

    return false;
}

bool cli_exec_file(CLI *cli, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return false;

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        /* Remove newline */
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';

        if (cli_exec(cli, line)) {
            fclose(f);
            return true; /* quit */
        }
    }

    fclose(f);
    return false;
}

void cli_repl(CLI *cli) {
    char line[1024];

    while (!cli->quit) {
        if (!cli->json_mode) {
            printf("emu64> ");
            fflush(stdout);
        }

        if (!fgets(line, sizeof(line), stdin)) {
            break;
        }

        /* Remove newline */
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';

        cli_exec(cli, line);
    }
}
