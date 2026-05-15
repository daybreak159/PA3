#include "monitor/watchpoint.h"
#include "monitor/expr.h"
#include <string.h>

#define NR_WP 32

static WP  wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool()
{
    int i;
    for (i = 0; i < NR_WP; i++)
    {
        wp_pool[i].NO         = i;
        wp_pool[i].next       = &wp_pool[i + 1];
        wp_pool[i].expr[0]    = '\0';
        wp_pool[i].last_value = 0;
        wp_pool[i].hit_count  = 0;
    }
    wp_pool[NR_WP - 1].next = NULL;

    head  = NULL;
    free_ = wp_pool;
}

WP* new_wp(char* expr_str, bool* success)
{
    uint32_t value;

    if (success == NULL)
    {
        return NULL;
    }

    *success = false;

    if (expr_str == NULL || *expr_str == '\0')
    {
        return NULL;
    }

    if (free_ == NULL)
    {
        printf("No free watchpoint available!\n");
        return NULL;
    }

    value = expr(expr_str, success);
    if (!*success)
    {
        return NULL;
    }

    WP* wp = free_;
    free_ = free_->next;

    strncpy(wp->expr, expr_str, sizeof(wp->expr) - 1);
    wp->expr[sizeof(wp->expr) - 1] = '\0';
    wp->last_value = value;
    wp->hit_count  = 0;
    wp->next       = NULL;

    if (head == NULL)
    {
        head = wp;
    }
    else
    {
        WP* p = head;
        while (p->next != NULL) p = p->next;
        p->next = wp;
    }

    *success = true;
    return wp;
}

bool free_wp(int no)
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

            p->expr[0]    = '\0';
            p->last_value = 0;
            p->hit_count  = 0;
            p->next = free_;
            free_ = p;
            return true;
        }
        prev = p;
        p = p->next;
    }

    return false;
}

void info_watchpoint()
{
    WP* p = head;
    if (p == NULL)
    {
        printf("No watchpoints.\n");
        return;
    }

    printf("%-5s %-28s %-12s %s\n", "Num", "Expression", "Value", "Hits");
    printf("---------------------------------------------------------------\n");
    while (p != NULL)
    {
        printf("%-5d %-28s 0x%08x %u\n", p->NO, p->expr, p->last_value, p->hit_count);
        p = p->next;
    }
}

bool check_watchpoint()
{
    WP* p = head;
    bool triggered = false;

    while (p != NULL)
    {
        bool success = true;
        uint32_t new_val = expr(p->expr, &success);
        if (!success)
        {
            printf("Failed to evaluate watchpoint %d: %s\n", p->NO, p->expr);
            p = p->next;
            continue;
        }

        if (new_val != p->last_value)
        {
            printf("Watchpoint %d triggered: %s\n", p->NO, p->expr);
            printf("Old value = 0x%08x (%u)\n", p->last_value, p->last_value);
            printf("New value = 0x%08x (%u)\n", new_val, new_val);
            p->last_value = new_val;
            p->hit_count++;
            triggered = true;
        }

        p = p->next;
    }
    return triggered;
}
