/* void function returning, void cast of a call */
void f() { return; }
int g() { (void)f(); return 0; }
