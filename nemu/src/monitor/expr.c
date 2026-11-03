#include "nemu.h"
#include "cpu/reg.h"
#include "memory/memory.h"

#include <errno.h>
#include <stdlib.h>
#include <regex.h>

enum { NOTYPE = 256, EQ, NE, AND, OR, NUM, HEX, REG, SYMB, DEREF, NEG, POS };

static const struct rule {
	const char *regex;
	int type;
} rules[] = {
	{"[[:space:]]+", NOTYPE},
	{"==", EQ}, {"!=", NE}, {"&&", AND}, {"\\|\\|", OR},
	{"0[xX][0-9a-fA-F]+", HEX}, {"[0-9]+", NUM},
	{"\\$[a-zA-Z][a-zA-Z0-9]*", REG},
	{"[a-zA-Z_][a-zA-Z0-9_]*", SYMB},
	{"\\+", '+'}, {"-", '-'}, {"\\*", '*'}, {"/", '/'},
	{"!", '!'}, {"\\(", '('}, {"\\)", ')'},
};
#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))
static regex_t re[NR_REGEX];

void init_regex(void)
{
	static bool initialized;
	if (initialized) return;
	for (size_t i = 0; i < NR_REGEX; i++) {
		int ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
		if (ret != 0) {
			char error[128];
			regerror(ret, &re[i], error, sizeof(error));
			fprintf(stderr, "Invalid expression regex: %s\n", error);
			abort();
		}
	}
	initialized = true;
}

typedef struct {
	int type;
	char str[32];
} Token;
static Token tokens[256];
static int nr_token;

static bool ends_operand(int type)
{
	return type == NUM || type == HEX || type == REG || type == SYMB || type == ')';
}

static bool make_token(const char *e)
{
	nr_token = 0;
	while (*e) {
		size_t i;
		regmatch_t match;
		for (i = 0; i < NR_REGEX; i++) {
			if (regexec(&re[i], e, 1, &match, 0) != 0 || match.rm_so != 0) continue;
			size_t len = match.rm_eo;
			if (rules[i].type != NOTYPE) {
				if (nr_token == sizeof(tokens) / sizeof(tokens[0]) ||
					len >= sizeof(tokens[0].str)) return false;
				Token *t = &tokens[nr_token];
				t->type = rules[i].type;
				if (nr_token == 0 || !ends_operand(tokens[nr_token - 1].type)) {
					if (t->type == '*') t->type = DEREF;
					if (t->type == '-') t->type = NEG;
					if (t->type == '+') t->type = POS;
				}
				memcpy(t->str, e, len);
				t->str[len] = '\0';
				nr_token++;
			}
			e += len;
			break;
		}
		if (i == NR_REGEX) return false;
	}
	return nr_token != 0;
}

static int precedence(int type)
{
	switch (type) {
	case OR: return 1;
	case AND: return 2;
	case EQ: case NE: return 3;
	case '+': case '-': return 4;
	case '*': case '/': return 5;
	default: return 0;
	}
}

uint32_t look_up_symtab(char *sym, bool *success);

/* Even short-circuited operands are parsed, but do not read memory or divide. */
static uint32_t eval(int p, int q, bool execute, bool *success)
{
	if (p > q) { *success = false; return 0; }
	int depth = 0, op = -1, priority = 6;
	bool enclosed = tokens[p].type == '(' && tokens[q].type == ')';
	for (int i = p; i <= q; i++) {
		int type = tokens[i].type;
		if (type == '(') depth++;
		else if (type == ')') {
			if (--depth < 0) { *success = false; return 0; }
		}
		if (depth == 0) {
			if (i < q) enclosed = false;
			int prec = precedence(type);
			/* The rightmost equal-precedence operator gives left associativity. */
			if (prec && prec <= priority) { op = i; priority = prec; }
		}
	}
	if (depth != 0) { *success = false; return 0; }
	if (enclosed) return eval(p + 1, q - 1, execute, success);
	if (op >= 0) {
		uint32_t a = eval(p, op - 1, execute, success);
		if (!*success) return 0;
		int type = tokens[op].type;
		bool rhs = execute && !(type == AND && !a) && !(type == OR && a);
		uint32_t b = eval(op + 1, q, rhs, success);
		if (!*success || !execute) return 0;
		switch (type) {
		case '+': return a + b;
		case '-': return a - b;
		case '*': return a * b;
		case '/':
			if (!b) { *success = false; return 0; }
			return a / b;
		case EQ: return a == b;
		case NE: return a != b;
		case AND: return a && b;
		case OR: return a || b;
		}
	}
	int type = tokens[p].type;
	if (type == DEREF || type == NEG || type == POS || type == '!') {
		uint32_t value = eval(p + 1, q, execute, success);
		if (!*success || !execute) return 0;
		if (type == NEG) return 0u - value;
		if (type == POS) return value;
		if (type == '!') return !value;
#if !defined(IA32_SEG) && !defined(IA32_PAGE)
		/* PA2 uses flat RAM; reject an invalid monitor address before memcpy. */
		if (value > MEM_SIZE_B - 4) { *success = false; return 0; }
#endif
		return vaddr_read(value, SREG_DS, 4);
	}
	if (p != q) { *success = false; return 0; }
	if (type == NUM || type == HEX) {
		char *end;
		errno = 0;
		unsigned long long value = strtoull(tokens[p].str, &end, type == HEX ? 16 : 10);
		if (errno || *end || value > UINT32_MAX) *success = false;
		return (uint32_t)value;
	}
	if (type == REG) return get_reg_val(tokens[p].str + 1, success);
	if (type == SYMB) return look_up_symtab(tokens[p].str, success);
	*success = false;
	return 0;
}

uint32_t expr(char *e, bool *success)
{
	if (!success) return 0;
	*success = false;
	if (!e || !make_token(e)) return 0;
	*success = true;
	uint32_t value = eval(0, nr_token - 1, true, success);
	return *success ? value : 0;
}
