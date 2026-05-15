#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"

#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

void cpu_exec(uint64_t);

/* We use the `readline' library to provide more flexibility to read from stdin. */
char* rl_gets()
{
    static char* line_read = NULL;

    if (line_read)
    {
        free(line_read);
        line_read = NULL;
    }

    line_read = readline("(nemu) ");

    if (line_read && *line_read) { add_history(line_read); }

    return line_read;
}

static int cmd_c(char* args)
{
    cpu_exec(-1);
    return 0;
}

static int cmd_q(char* args) { return -1; }

static int cmd_help(char* args);
static int cmd_si(char* args);
static int cmd_info(char* args);
static int cmd_x(char* args);
static int cmd_p(char* args);
static int cmd_w(char* args);
static int cmd_d(char* args);

static struct
{
    char* name;
    char* description;
    int (*handler)(char*);
} cmd_table[] = {
    {"help", "Display informations about all supported commands", cmd_help},
    {"c", "Continue the execution of the program", cmd_c},
    {"q", "Exit NEMU", cmd_q},
    // 2310675: 阶段1 - 基础调试命令
    {"si", "Step N instructions (default N=1)", cmd_si},
    {"info", "Display program info (info r: registers, info w: watchpoints)", cmd_info},
    {"x", "Examine memory: x N EXPR", cmd_x},
    // 2310675: 阶段2 - 表达式求值
    {"p", "Print expression value", cmd_p},
    // 2310675: 阶段3 - 监视点
    {"w", "Set watchpoint: w EXPR", cmd_w},
    {"d", "Delete watchpoint: d N", cmd_d},

    /* TODO: Add more commands */

};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char* args)
{
    /* extract the first argument */
    char* arg = strtok(NULL, " ");
    int   i;

    if (arg == NULL)
    {
        /* no argument given */
        for (i = 0; i < NR_CMD; i++) { printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description); }
    }
    else
    {
        for (i = 0; i < NR_CMD; i++)
        {
            if (strcmp(arg, cmd_table[i].name) == 0)
            {
                printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
                return 0;
            }
        }
        printf("Unknown command '%s'\n", arg);
    }
    return 0;
}

// 2310675: 阶段1 - si 命令：单步执行 N 条指令
static int cmd_si(char* args)
{
    uint64_t n = 1;
    if (args != NULL)
    {
        sscanf(args, "%lu", &n);
    }
    cpu_exec(n);
    return 0;
}

// 2310675: 阶段1 - info 命令：打印程序状态
static int cmd_info(char* args)
{
    if (args == NULL)
    {
        printf("Usage: info r (registers) or info w (watchpoints)\n");
        return 0;
    }

    if (strcmp(args, "r") == 0)
    {
        printf("Register states:\n");
        printf("  eax = 0x%08x\n", cpu.eax);
        printf("  ecx = 0x%08x\n", cpu.ecx);
        printf("  edx = 0x%08x\n", cpu.edx);
        printf("  ebx = 0x%08x\n", cpu.ebx);
        printf("  esp = 0x%08x\n", cpu.esp);
        printf("  ebp = 0x%08x\n", cpu.ebp);
        printf("  esi = 0x%08x\n", cpu.esi);
        printf("  edi = 0x%08x\n", cpu.edi);
        printf("  eip = 0x%08x\n", cpu.eip);
    }
    else if (strcmp(args, "w") == 0)
    {
        // 2310675: 阶段3 - info w 显示监视点
        info_watchpoint();
    }
    else
    {
        printf("Unknown info subcommand: %s\n", args);
    }
    return 0;
}

// 2310675: 阶段1 - x 命令：扫描内存
static int cmd_x(char* args)
{
    if (args == NULL)
    {
        printf("Usage: x N EXPR\n");
        return 0;
    }

    int n;
    char* expr_str = strtok(args, " ");
    if (expr_str == NULL)
    {
        printf("Usage: x N EXPR\n");
        return 0;
    }

    sscanf(expr_str, "%d", &n);
    expr_str = strtok(NULL, "");

    if (expr_str == NULL)
    {
        printf("Usage: x N EXPR\n");
        return 0;
    }

    bool success;
    vaddr_t addr = expr(expr_str, &success);
    if (!success)
    {
        printf("Failed to evaluate expression\n");
        return 0;
    }

    printf("Memory from 0x%08x:\n", addr);
    for (int i = 0; i < n; i++)
    {
        uint32_t val = vaddr_read(addr + i * 4, 4);
        printf("0x%08x: 0x%08x\n", addr + i * 4, val);
    }

    return 0;
}

// 2310675: 阶段2 - p 命令：打印表达式求值结果
static int cmd_p(char* args)
{
    if (args == NULL)
    {
        printf("Usage: p EXPR\n");
        return 0;
    }

    bool success;
    uint32_t val = expr(args, &success);
    if (success)
    {
        printf("0x%08x\n", val);
    }
    else
    {
        printf("Failed to evaluate expression\n");
    }
    return 0;
}

// 2310675: 阶段3 - w 命令：设置监视点
static int cmd_w(char* args)
{
    if (args == NULL)
    {
        printf("Usage: w EXPR\n");
        return 0;
    }

    bool success = true;
    WP*  wp      = new_wp(args, &success);
    if (!success || wp == NULL)
    {
        printf("Failed to evaluate expression\n");
        return 0;
    }

    if (wp != NULL)
    {
        printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
        printf("Initial value = 0x%08x (%u)\n", wp->last_value, wp->last_value);
    }
    return 0;
}

// 2310675: 阶段3 - d 命令：删除监视点
static int cmd_d(char* args)
{
    if (args == NULL)
    {
        printf("Usage: d N\n");
        return 0;
    }

    int no;
    if (sscanf(args, "%d", &no) != 1)
    {
        printf("Usage: d N\n");
        return 0;
    }

    if (!free_wp(no))
    {
        printf("Watchpoint %d not found.\n", no);
        return 0;
    }

    printf("Watchpoint %d deleted.\n", no);
    return 0;
}

void ui_mainloop(int is_batch_mode)
{
    if (is_batch_mode)
    {
        cmd_c(NULL);
        return;
    }

    while (1)
    {
        char* str     = rl_gets();
        char* str_end = str + strlen(str);

        /* extract the first token as the command */
        char* cmd = strtok(str, " ");
        if (cmd == NULL) { continue; }

        /* treat the remaining string as the arguments,
         * which may need further parsing
         */
        char* args = cmd + strlen(cmd) + 1;
        if (args >= str_end) { args = NULL; }

#ifdef HAS_IOE
        extern void sdl_clear_event_queue(void);
        sdl_clear_event_queue();
#endif

        int i;
        for (i = 0; i < NR_CMD; i++)
        {
            if (strcmp(cmd, cmd_table[i].name) == 0)
            {
                if (cmd_table[i].handler(args) < 0) { return; }
                break;
            }
        }

        if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
    }
}
