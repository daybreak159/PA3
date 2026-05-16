#include "common.h"
#include "syscall.h"
#include "memory.h"
#include "fs.h"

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
        case SYS_open:
            a[0] = fs_open((const char*)a[1], a[2], a[3]);
            break;
        case SYS_read:
            a[0] = fs_read(a[1], (void*)a[2], a[3]);
            break;
        case SYS_write:
            a[0] = fs_write(a[1], (const void*)a[2], a[3]);
            break;
        case SYS_close:
            a[0] = fs_close(a[1]);
            break;
        case SYS_lseek:
            a[0] = fs_lseek(a[1], a[2], a[3]);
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
