#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint
{
    int                NO;
    struct watchpoint* next;

    char               expr[128];
    uint32_t           last_value;
    uint32_t           hit_count;

} WP;

void init_wp_pool();
WP* new_wp(char* expr_str, bool* success);
bool free_wp(int no);
void info_watchpoint();
bool check_watchpoint();

#endif
