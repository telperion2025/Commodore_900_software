/* __P macro with double parentheses (4.4BSD style) */
#define __P(x) ()
int f __P((int, char *));
int g() { return 0; }
