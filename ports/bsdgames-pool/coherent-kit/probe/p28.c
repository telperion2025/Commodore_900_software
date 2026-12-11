/* function returning a pointer to function */
int one() { return 1; }
int (*pick())() { return one; }
