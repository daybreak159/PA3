#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>
#include <stdlib.h>
#include <string.h>

enum
{
    TK_NOTYPE = 256,
    TK_EQ,
    // 2310675: 阶段2 - 添加算术运算符 token 类型
    TK_ADD,
    TK_SUB,
    TK_MUL,
    TK_DIV,
    TK_LPAREN,
    TK_RPAREN,
    // 2310675: 添加数字 token 类型
    TK_NUM,
    // 2310675: 添加寄存器 token 类型
    TK_REG,
    // 2310675: 添加指针解引用 token 类型
    TK_DEREF,
    // 2310675: 添加关系运算符 token 类型
    TK_NE,
    TK_LE,
    TK_GE,
    TK_LT,
    TK_GT,
    // 2310675: 添加逻辑运算符 token 类型
    TK_AND,
    TK_OR

    /* TODO: Add more token types */

};

static struct rule
{
    char* regex;
    int   token_type;
} rules[] = {

    /* TODO: Add more rules.
     * Pay attention to the precedence level of different rules.
     */

    // 2310675: 阶段2 - 规则按优先级从低到高排列（优先级低的在前，匹配时会优先匹配）
    // 注意：逻辑运算符 &&, || 优先级最低，应该最先匹配
    {" +", TK_NOTYPE},                    // spaces (跳过)
    {"==", TK_EQ},                         // equal
    {"!=", TK_NE},                         // not equal
    {"<=", TK_LE},                         // less or equal
    {">=", TK_GE},                         // greater or equal
    {"<", TK_LT},                          // less than
    {">", TK_GT},                          // greater than
    {"\\+", TK_ADD},                       // plus
    {"-", TK_SUB},                         // minus
    {"\\*", TK_MUL},                       // multiply (also pointer dereference)
    {"/", TK_DIV},                         // divide
    {"\\(", TK_LPAREN},                    // left parenthesis
    {"\\)", TK_RPAREN},                    // right parenthesis
    // 2310675: 添加逻辑运算符（优先级最低，放在最后）
    {"&&", TK_AND},                        // logical and
    {"\\|\\|", TK_OR},                      // logical or (需要转义 |)
    // 2310675: 数字和寄存器必须在运算符之后匹配，避免冲突
    {"0x[0-9a-fA-F]+", TK_NUM},            // hexadecimal number
    {"[0-9]+", TK_NUM},                    // decimal number
    {"\\$[a-z]+", TK_REG}                  // register

};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex()
{
    int  i;
    char error_msg[128];
    int  ret;

    for (i = 0; i < NR_REGEX; i++)
    {
        ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
        if (ret != 0)
        {
            regerror(ret, &re[i], error_msg, 128);
            panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
        }
    }
}

typedef struct token
{
    int  type;
    char str[32];
} Token;

Token tokens[32];
int   nr_token;

static bool make_token(char* e)
{
    int        position = 0;
    int        i;
    regmatch_t pmatch;

    nr_token = 0;

    while (e[position] != '\0')
    {
        /* Try all rules one by one. */
        for (i = 0; i < NR_REGEX; i++)
        {
            if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0)
            {
                char* substr_start = e + position;
                int   substr_len   = pmatch.rm_eo;

                Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
                    i,
                    rules[i].regex,
                    position,
                    substr_len,
                    substr_len,
                    substr_start);
                position += substr_len;

                /* TODO: Now a new token is recognized with rules[i]. Add codes
                 * to record the token in the array `tokens'. For certain types
                 * of tokens, some extra actions should be performed.
                 */

                // 2310675: 阶段2 - 记录 token 到 tokens 数组
                switch (rules[i].token_type)
                {
                    case TK_NOTYPE: break;  // 空格跳过，不记录
                    case TK_NUM:
                    case TK_REG:
                        // 复制匹配的字符串到 token
                        if (substr_len >= 32) { substr_len = 31; }
                        strncpy(tokens[nr_token].str, substr_start, substr_len);
                        tokens[nr_token].str[substr_len] = '\0';
                        tokens[nr_token].type = rules[i].token_type;
                        nr_token++;
                        break;
                    default:
                        // 运算符只需要记录类型
                        tokens[nr_token].type = rules[i].token_type;
                        nr_token++;
                        break;
                }

                break;
            }
        }

        if (i == NR_REGEX)
        {
            printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
            return false;
        }
    }

    return true;
}

// 2310675: 阶段2 - 前向声明
static uint32_t eval_expr(int p, int q, bool* success);
static uint32_t eval_factor(int p, int q, bool* success);
static uint32_t eval_term(int p, int q, bool* success);

// 2310675: 阶段2 - 检查表达式是否被一对匹配的括号包围
static bool check_parentheses(int p, int q)
{
    if (tokens[p].type != TK_LPAREN || tokens[q].type != TK_RPAREN)
        return false;

    int count = 0;
    for (int i = p; i <= q; i++)
    {
        if (tokens[i].type == TK_LPAREN) count++;
        else if (tokens[i].type == TK_RPAREN) count--;
        if (count == 0 && i < q) return false;
    }
    return count == 0;
}

// 2310675: 阶段2 - 获取寄存器值
static uint32_t get_reg_val(char* reg_name)
{
    if (strcmp(reg_name, "$eax") == 0) return cpu.eax;
    if (strcmp(reg_name, "$ecx") == 0) return cpu.ecx;
    if (strcmp(reg_name, "$edx") == 0) return cpu.edx;
    if (strcmp(reg_name, "$ebx") == 0) return cpu.ebx;
    if (strcmp(reg_name, "$esp") == 0) return cpu.esp;
    if (strcmp(reg_name, "$ebp") == 0) return cpu.ebp;
    if (strcmp(reg_name, "$esi") == 0) return cpu.esi;
    if (strcmp(reg_name, "$edi") == 0) return cpu.edi;
    if (strcmp(reg_name, "$eip") == 0) return cpu.eip;
    return 0;
}

// 2310675: 阶段2 - 解析数字（支持十进制和十六进制）
static uint32_t parse_num(char* str)
{
    if (str[0] == '0' && (str[1] == 'x' || str[1] == 'X'))
        return strtoul(str, NULL, 16);
    return strtoul(str, NULL, 10);
}

// 2310675: 阶段2 - 求值因子 factor
static uint32_t eval_factor(int p, int q, bool* success)
{
    *success = true;

    if (p > q)
    {
        *success = false;
        return 0;
    }

    // 只有一个 token
    if (p == q)
    {
        if (tokens[p].type == TK_NUM)
            return parse_num(tokens[p].str);
        else if (tokens[p].type == TK_REG)
            return get_reg_val(tokens[p].str);
        else
        {
            *success = false;
            return 0;
        }
    }

    // 被括号包围
    if (check_parentheses(p, q))
        return eval_expr(p + 1, q - 1, success);

    // 指针解引用：* factor
    if (tokens[p].type == TK_DEREF)
    {
        uint32_t addr = eval_factor(p + 1, q, success);
        if (!*success) return 0;
        return vaddr_read(addr, 4);
    }

    // 负号处理（单目负号）
    if (tokens[p].type == TK_SUB && p == q - 1)
    {
        return -eval_factor(p + 1, q, success);
    }

    *success = false;
    return 0;
}

// 2310675: 阶段2 - 求值项 term（乘除）
static uint32_t eval_term(int p, int q, bool* success)
{
    *success = true;

    int op_pos = -1;
    for (int i = q; i >= p; i--)
    {
        if (tokens[i].type == TK_MUL || tokens[i].type == TK_DIV)
        {
            // 检查是否在括号内
            int paren_count = 0;
            bool in_paren = false;
            for (int j = p; j < i; j++)
            {
                if (tokens[j].type == TK_LPAREN) paren_count++;
                else if (tokens[j].type == TK_RPAREN) paren_count--;
            }
            in_paren = (paren_count > 0);

            if (!in_paren)
            {
                op_pos = i;
                break;
            }
        }
    }

    if (op_pos == -1)
        return eval_factor(p, q, success);

    uint32_t val1 = eval_term(p, op_pos - 1, success);
    if (!*success) return 0;
    uint32_t val2 = eval_factor(op_pos + 1, q, success);
    if (!*success) return 0;

    if (tokens[op_pos].type == TK_MUL)
        return val1 * val2;
    else
        return val1 / val2;
}

// 2310675: 阶段2 - 辅助函数：检查是否在括号内
static bool in_parentheses(int p, int i)
{
    int paren_count = 0;
    for (int j = p; j < i; j++)
    {
        if (tokens[j].type == TK_LPAREN) paren_count++;
        else if (tokens[j].type == TK_RPAREN) paren_count--;
    }
    return paren_count > 0;
}

// 2310675: 阶段2 - 求值关系运算（==, !=, <, >, <=, >=）
static uint32_t eval_rel(int p, int q, bool* success)
{
    *success = true;

    // 检查是否被括号包围
    if (check_parentheses(p, q))
        return eval_rel(p + 1, q - 1, success);

    // 找关系运算符
    int op_pos = -1;
    for (int i = q; i >= p; i--)
    {
        if (tokens[i].type == TK_EQ || tokens[i].type == TK_NE ||
            tokens[i].type == TK_LT || tokens[i].type == TK_GT ||
            tokens[i].type == TK_LE || tokens[i].type == TK_GE)
        {
            if (!in_parentheses(p, i))
            {
                op_pos = i;
                break;
            }
        }
    }

    if (op_pos == -1)
    {
        // 没有关系运算符，找加减
        // 找加减运算符
        int add_pos = -1;
        for (int i = q; i >= p; i--)
        {
            if (tokens[i].type == TK_ADD || tokens[i].type == TK_SUB)
            {
                if (!in_parentheses(p, i))
                {
                    add_pos = i;
                    break;
                }
            }
        }

        if (add_pos == -1)
            return eval_term(p, q, success);

        uint32_t val1 = eval_rel(p, add_pos - 1, success);
        if (!*success) return 0;
        uint32_t val2 = eval_term(add_pos + 1, q, success);
        if (!*success) return 0;

        if (tokens[add_pos].type == TK_ADD)
            return val1 + val2;
        else
            return val1 - val2;
    }

    uint32_t val1 = eval_rel(p, op_pos - 1, success);
    if (!*success) return 0;
    uint32_t val2 = eval_rel(op_pos + 1, q, success);
    if (!*success) return 0;

    switch (tokens[op_pos].type)
    {
        case TK_EQ:  return val1 == val2;
        case TK_NE:  return val1 != val2;
        case TK_LT:  return val1 < val2;
        case TK_GT:  return val1 > val2;
        case TK_LE:  return val1 <= val2;
        case TK_GE:  return val1 >= val2;
        default: *success = false; return 0;
    }
}

// 2310675: 阶段2 - 求值逻辑与 (&&)
static uint32_t eval_logical_and(int p, int q, bool* success)
{
    *success = true;

    // 检查是否被括号包围
    if (check_parentheses(p, q))
        return eval_logical_and(p + 1, q - 1, success);

    // 找 && 运算符
    int op_pos = -1;
    for (int i = q; i >= p; i--)
    {
        if (tokens[i].type == TK_AND)
        {
            if (!in_parentheses(p, i))
            {
                op_pos = i;
                break;
            }
        }
    }

    if (op_pos == -1)
    {
        // 没有 &&，处理关系运算
        return eval_rel(p, q, success);
    }

    uint32_t val1 = eval_logical_and(p, op_pos - 1, success);
    if (!*success) return 0;
    uint32_t val2 = eval_logical_and(op_pos + 1, q, success);
    if (!*success) return 0;

    return (val1 && val2);
}

// 2310675: 阶段2 - 求值逻辑或 (||)
static uint32_t eval_logical_or(int p, int q, bool* success)
{
    *success = true;

    // 检查是否被括号包围
    if (check_parentheses(p, q))
        return eval_logical_or(p + 1, q - 1, success);

    // 找 || 运算符
    int op_pos = -1;
    for (int i = q; i >= p; i--)
    {
        if (tokens[i].type == TK_OR)
        {
            if (!in_parentheses(p, i))
            {
                op_pos = i;
                break;
            }
        }
    }

    if (op_pos == -1)
    {
        // 没有 ||，处理逻辑与
        return eval_logical_and(p, q, success);
    }

    uint32_t val1 = eval_logical_or(p, op_pos - 1, success);
    if (!*success) return 0;
    uint32_t val2 = eval_logical_or(op_pos + 1, q, success);
    if (!*success) return 0;

    return (val1 || val2);
}

// 2310675: 阶段2 - 求值表达式（顶层入口，处理 ||）
static uint32_t eval_expr(int p, int q, bool* success)
{
    *success = true;

    // 直接调用逻辑或处理
    return eval_logical_or(p, q, success);
}

uint32_t expr(char* e, bool* success)
{
    if (!make_token(e))
    {
        *success = false;
        return 0;
    }

    // 2310675: 阶段2 - 处理指针解引用：把 *num 转换成 TK_DEREF + TK_NUM
    for (int i = 0; i < nr_token - 1; i++)
    {
        if (tokens[i].type == TK_MUL)
        {
            // * 后面是数字或寄存器或括号，才是解引用
            if (tokens[i + 1].type == TK_NUM ||
                tokens[i + 1].type == TK_REG ||
                tokens[i + 1].type == TK_LPAREN)
            {
                // 前一个 token 不是数字/寄存器/右括号，才是解引用
                bool is_deref = true;
                if (i > 0)
                {
                    if (tokens[i - 1].type == TK_NUM ||
                        tokens[i - 1].type == TK_REG ||
                        tokens[i - 1].type == TK_RPAREN)
                    {
                        is_deref = false;
                    }
                }
                if (is_deref)
                {
                    tokens[i].type = TK_DEREF;
                }
            }
        }
    }

    // 2310675: 阶段2 - 递归求值
    return eval_expr(0, nr_token - 1, success);
}
