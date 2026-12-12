/* calls through function pointers in structs, the K&R way */
struct op { int (*fn)(); };
int one() { return 1; }
struct op o = { one };
int g() { struct op *p = &o; return (*p->fn)() + (*o.fn)(); }
