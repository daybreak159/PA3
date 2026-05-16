#include "common.h"
#include "syscall.h"
#include "memory.h"

_RegSet* do_syscall(_RegSet* r)
{
    uintptr_t a[4];
    a[0] = SYSCALL_ARG1(r);
    a[1] = SYSCALL_ARG2(r);
    a[2] = SYSCALL_ARG3(r);
    a[3] = SYSCALL_ARG4(r);

    switch (a[0])
    {
        case SYS_none:
            a[0] = 1;
            break;
        case SYS_write:
            if (a[1] == 1 || a[1] == 2)
            {
                const char* buf = (const char*)a[2];
                for (uintptr_t i = 0; i < a[3]; i++)
                {
                    _putc(buf[i]);
                }
                a[0] = a[3];
            }
            else
            {
                a[0] = -1;
            }
            break;
        case SYS_brk:
            a[0] = mm_brk(a[1]);
            break;
        case SYS_exit:
            _halt(a[1]);
            break;
        default: panic("Unhandled syscall ID = %d", a[0]);
    }

    SYSCALL_ARG1(r) = a[0];
    return r;
}
