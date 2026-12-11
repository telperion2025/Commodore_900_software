/* stringize and token paste (ANSI cpp) */
#define STR(x) #x
#define CAT(a,b) a##b
char *s = STR(hello);
int CAT(fo,o) = 1;
