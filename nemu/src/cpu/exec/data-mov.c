#include "cpu/exec.h"

make_EHelper(mov)
{
    operand_write(id_dest, &id_src->val);
    print_asm_template2(mov);
}

make_EHelper(push)
{
    rtl_push(&id_dest->val);

    print_asm_template1(push);
}

make_EHelper(pop)
{
    rtl_pop(&t2);
    operand_write(id_dest, &t2);

    print_asm_template1(pop);
}

make_EHelper(pusha)
{
    TODO();

    print_asm("pusha");
}

make_EHelper(popa)
{
    TODO();

    print_asm("popa");
}

make_EHelper(leave)
{
    rtl_mv(&cpu.esp, &cpu.ebp);
    rtl_pop(&t2);
    rtl_sr_l(R_EBP, &t2);

    print_asm("leave");
}

make_EHelper(cltd)
{
    if (decoding.is_operand_size_16)
    {
        reg_w(R_DX) = ((int16_t)reg_w(R_AX) < 0) ? 0xffff : 0x0000;
    }
    else
    {
        reg_l(R_EDX) = ((int32_t)reg_l(R_EAX) < 0) ? 0xffffffffu : 0x00000000u;
    }

    print_asm(decoding.is_operand_size_16 ? "cwtl" : "cltd");
}

make_EHelper(cwtl)
{
    if (decoding.is_operand_size_16)
    {
        reg_w(R_AX) = (uint16_t)(int16_t)(int8_t)reg_b(R_AL);
    }
    else
    {
        reg_l(R_EAX) = (uint32_t)(int32_t)(int16_t)reg_w(R_AX);
    }

    print_asm(decoding.is_operand_size_16 ? "cbtw" : "cwtl");
}

make_EHelper(movsx)
{
    id_dest->width = decoding.is_operand_size_16 ? 2 : 4;
    rtl_sext(&t2, &id_src->val, id_src->width);
    operand_write(id_dest, &t2);
    print_asm_template2(movsx);
}

make_EHelper(movzx)
{
    id_dest->width = decoding.is_operand_size_16 ? 2 : 4;
    operand_write(id_dest, &id_src->val);
    print_asm_template2(movzx);
}

make_EHelper(lea)
{
    rtl_li(&t2, id_src->addr);
    operand_write(id_dest, &t2);
    print_asm_template2(lea);
}
