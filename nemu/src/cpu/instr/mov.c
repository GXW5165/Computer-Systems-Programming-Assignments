#include "cpu/instr.h"

static void instr_execute_2op() 
{
	operand_read(&opr_src);
	opr_dest.val = opr_src.val;
	operand_write(&opr_dest);
}

make_instr_impl_2op(mov, r, rm, b)
make_instr_impl_2op(mov, r, rm, v)
make_instr_impl_2op(mov, rm, r, b)
make_instr_impl_2op(mov, rm, r, v)
make_instr_impl_2op(mov, i, rm, b)
make_instr_impl_2op(mov, i, rm, v)
make_instr_impl_2op(mov, i, r, b)
make_instr_impl_2op(mov, i, r, v)
make_instr_impl_2op(mov, a, o, b)
make_instr_impl_2op(mov, a, o, v)
make_instr_impl_2op(mov, o, a, b)
make_instr_impl_2op(mov, o, a, v)

// Control-register transfers always use 32 bits, even with a 66 prefix.
make_instr_func(mov_c2r_l)
{
	assert((instr_fetch(eip + 1, 1) & 0xc0) == 0xc0);
	OPERAND cr, reg;
	cr.data_size = reg.data_size = 32;
	int len = 1 + modrm_r_rm(eip + 1, &cr, &reg);
	cr.type = OPR_CREG;
	print_asm_2("mov", "l", len, &cr, &reg);
	operand_read(&cr);
	reg.val = cr.val;
	operand_write(&reg);
	return len;
}

make_instr_func(mov_r2c_l)
{
	assert((instr_fetch(eip + 1, 1) & 0xc0) == 0xc0);
	OPERAND cr, reg;
	cr.data_size = reg.data_size = 32;
	int len = 1 + modrm_r_rm(eip + 1, &cr, &reg);
	cr.type = OPR_CREG;
	print_asm_2("mov", "l", len, &reg, &cr);
	operand_read(&reg);
	cr.val = reg.val;
	operand_write(&cr);
	return len;
}

make_instr_func(mov_rm2s_w)
{
#ifdef IA32_SEG
	OPERAND seg, src;
	seg.data_size = src.data_size = 16;
	int len = 1 + modrm_r_rm(eip + 1, &seg, &src);
	assert(seg.addr < 6 && seg.addr != SREG_CS);
	seg.type = OPR_SREG;
	print_asm_2("mov", "w", len, &src, &seg);
	operand_read(&src);
	seg.val = src.val;
	operand_write(&seg);
	// The teaching kernel loads selectors before setting CR0.PE.
	load_sreg(seg.addr);
	return len;
#else
	return inv(eip, opcode);
#endif
}

make_instr_func(mov_zrm82r_v) {
	int len = 1;
	OPERAND r, rm;
	r.data_size = data_size;
	rm.data_size = 8;
	len += modrm_r_rm(eip + 1, &r, &rm);
	
	operand_read(&rm);
	r.val = rm.val;
	operand_write(&r);

	print_asm_2("mov", "", len, &rm, &r);
	return len;
}

make_instr_func(mov_zrm162r_l) {
        int len = 1;
        OPERAND r, rm;
        r.data_size = 32;
        rm.data_size = 16;
        len += modrm_r_rm(eip + 1, &r, &rm);

        operand_read(&rm);
        r.val = rm.val;
        operand_write(&r);
	print_asm_2("mov", "", len, &rm, &r);
        return len;
}

make_instr_func(mov_srm82r_v) {
        int len = 1;
        OPERAND r, rm;
        r.data_size = data_size;
        rm.data_size = 8;
        len += modrm_r_rm(eip + 1, &r, &rm);
        
	operand_read(&rm);
        r.val = sign_ext(rm.val, 8);
        operand_write(&r);
	print_asm_2("mov", "", len, &rm, &r);
        return len;
}

make_instr_func(mov_srm162r_l) {
        int len = 1;
        OPERAND r, rm;
        r.data_size = 32;
        rm.data_size = 16;
        len += modrm_r_rm(eip + 1, &r, &rm);
        operand_read(&rm);
        r.val = sign_ext(rm.val, 16);
        operand_write(&r);

	print_asm_2("mov", "", len, &rm, &r);
        return len;
}
