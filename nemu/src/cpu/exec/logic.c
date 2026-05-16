#include "cpu/exec.h"

make_EHelper(test)
{
    rtl_and(&t2, &id_dest->val, &id_src->val);
    rtl_update_ZFSF(&t2, id_dest->width);
    rtl_li(&t0, 0);
    rtl_set_CF(&t0);
    rtl_set_OF(&t0);

    print_asm_template2(test);
}

make_EHelper(and)
{
    rtl_and(&t2, &id_dest->val, &id_src->val);
    operand_write(id_dest, &t2);
    rtl_update_ZFSF(&t2, id_dest->width);
    rtl_li(&t0, 0);
    rtl_set_CF(&t0);
    rtl_set_OF(&t0);

    print_asm_template2(and);
}

make_EHelper(xor)
{
    rtl_xor(&t2, &id_dest->val, &id_src->val);
    operand_write(id_dest, &t2);
    rtl_update_ZFSF(&t2, id_dest->width);
    rtl_li(&t0, 0);
    rtl_set_CF(&t0);
    rtl_set_OF(&t0);

    print_asm_template2(xor);
}

make_EHelper(or)
{
    rtl_or(&t2, &id_dest->val, &id_src->val);
    operand_write(id_dest, &t2);
    rtl_update_ZFSF(&t2, id_dest->width);
    rtl_li(&t0, 0);
    rtl_set_CF(&t0);
    rtl_set_OF(&t0);

    print_asm_template2(or);
}

make_EHelper(rol)
{
    uint32_t bits = id_dest->width * 8;
    uint32_t mask = (id_dest->width == 4 ? 0xffffffffu : ((1u << bits) - 1));
    uint32_t count = id_src->val & 0x1f;
    uint32_t value = id_dest->val & mask;

    if (bits != 0) { count %= bits; }
    if (count != 0) {
        t2 = ((value << count) | (value >> (bits - count))) & mask;
        operand_write(id_dest, &t2);
    }

    print_asm_template2(rol);
}

make_EHelper(sar)
{
    rtl_sar(&t2, &id_dest->val, &id_src->val);
    operand_write(id_dest, &t2);
    rtl_update_ZFSF(&t2, id_dest->width);
    // unnecessary to update CF and OF in NEMU

    print_asm_template2(sar);
}

make_EHelper(shl)
{
    rtl_shl(&t2, &id_dest->val, &id_src->val);
    operand_write(id_dest, &t2);
    rtl_update_ZFSF(&t2, id_dest->width);
    // unnecessary to update CF and OF in NEMU

    print_asm_template2(shl);
}

make_EHelper(shr)
{
    rtl_shr(&t2, &id_dest->val, &id_src->val);
    operand_write(id_dest, &t2);
    rtl_update_ZFSF(&t2, id_dest->width);
    // unnecessary to update CF and OF in NEMU

    print_asm_template2(shr);
}

make_EHelper(setcc)
{
    uint8_t subcode = decoding.opcode & 0xf;
    rtl_setcc(&t2, subcode);
    operand_write(id_dest, &t2);

    print_asm("set%s %s", get_cc_name(subcode), id_dest->str);
}

make_EHelper(not)
{
    rtl_mv(&t2, &id_dest->val);
    rtl_not(&t2);
    operand_write(id_dest, &t2);

    print_asm_template1(not);
}

make_EHelper(bsr)
{
    uint32_t bits = id_src->width * 8;
    uint32_t mask = (id_src->width == 4 ? 0xffffffffu : ((1u << bits) - 1));
    uint32_t value = id_src->val & mask;

    if (value == 0)
    {
        rtl_li(&t0, 1);
        rtl_set_ZF(&t0);
    }
    else
    {
        rtl_li(&t0, 0);
        rtl_set_ZF(&t0);
        t2 = bits - 1;
        while (((value >> t2) & 0x1) == 0)
        {
            t2--;
        }
        operand_write(id_dest, &t2);
    }

    print_asm_template2(bsr);
}
