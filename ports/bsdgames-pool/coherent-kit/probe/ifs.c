/* nested #ifdef / #ifndef / #if arithmetic / #undef */
#define A 3
#if A > 2
#ifndef B
int x = 1;
#endif
#endif
#undef A
#ifdef A
int y = 2;
#endif
