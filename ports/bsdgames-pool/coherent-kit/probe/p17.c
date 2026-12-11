/* typedef of a function pointer, function pointer call */
typedef int (*fp)();
int one() { return 1; }
fp t = one;
int g() { return (*t)() + t(); }
