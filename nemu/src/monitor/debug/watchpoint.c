#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP  wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool()
{
    int i;
    for (i = 0; i < NR_WP; i++)
    {
        wp_pool[i].NO   = i;
        wp_pool[i].next = &wp_pool[i + 1];
    }
    wp_pool[NR_WP - 1].next = NULL;

    head  = NULL;
    free_ = wp_pool;
}

// 2310675: 阶段3 - 从空闲链表中返回一个监视点
WP* new_wp(char* expr_str, uint32_t value)
{
    if (free_ == NULL)
    {
        printf("No free watchpoint available!\n");
        return NULL;
    }

    WP* wp = free_;
    free_ = free_->next;

    // 初始化监视点
    wp->NO = wp->NO;  // 保持序号
    strncpy(wp->expr, expr_str, 31);
    wp->expr[31] = '\0';
    wp->value = value;
    wp->valid = true;
    wp->next = NULL;

    // 加入使用中的链表
    WP* p = head;
    if (p == NULL)
    {
        head = wp;
    }
    else
    {
        while (p->next != NULL) p = p->next;
        p->next = wp;
    }

    return wp;
}

// 2310675: 阶段3 - 释放监视点
void free_wp(int no)
{
    WP* prev = NULL;
    WP* p = head;

    while (p != NULL)
    {
        if (p->NO == no)
        {
            // 从使用链表中移除
            if (prev == NULL)
                head = p->next;
            else
                prev->next = p->next;

            // 加入空闲链表
            p->next = free_;
            free_ = p;
            printf("Watchpoint %d deleted.\n", no);
            return;
        }
        prev = p;
        p = p->next;
    }

    printf("Watchpoint %d not found.\n", no);
}

// 2310675: 阶段3 - 打印所有监视点信息
void info_watchpoint()
{
    WP* p = head;
    if (p == NULL)
    {
        printf("No watchpoints.\n");
        return;
    }

    printf("%-5s %-20s %s\n", "Num", "Expression", "Value");
    printf("------------------------------------------------\n");
    while (p != NULL)
    {
        printf("%-5d %-20s 0x%08x\n", p->NO, p->expr, p->value);
        p = p->next;
    }
}

// 2310675: 阶段3 - 检查监视点是否触发
// 返回值：如果有监视点触发，返回true；否则返回false
bool check_watchpoint()
{
    WP* p = head;
    while (p != NULL)
    {
        bool success;
        uint32_t new_val = expr(p->expr, &success);
        if (!success)
        {
            // 表达式求值失败，跳过
            p = p->next;
            continue;
        }

        if (p->valid && new_val != p->value)
        {
            // 值发生变化，触发监视点
            printf("\n*** Watchpoint %d triggered: %s changed from 0x%08x to 0x%08x ***\n",
                   p->NO, p->expr, p->value, new_val);
            p->value = new_val;
            return true;
        }

        // 首次设置，记录初始值
        if (!p->valid)
        {
            p->value = new_val;
            p->valid = true;
        }

        p = p->next;
    }
    return false;
}

/* TODO: Implement the functionality of watchpoint */
