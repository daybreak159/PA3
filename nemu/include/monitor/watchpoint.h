#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint
{
    int                NO;
    struct watchpoint* next;

    // 2310675: 阶段3 - 添加更多成员
    char               expr[32];   // 监视的表达式
    uint32_t           value;      // 当前值
    bool               valid;      // 是否有效（首次设置时记录值）

} WP;

void init_wp_pool();
WP* new_wp(char* expr_str, uint32_t value);
void free_wp(int no);
void info_watchpoint();
bool check_watchpoint();

#endif
