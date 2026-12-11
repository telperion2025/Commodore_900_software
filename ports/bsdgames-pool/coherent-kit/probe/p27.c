/* declaration after statement inside block, and block-scope declarations */
int g() { int a = 1; { int b = a; a = b + 1; } return a; }
