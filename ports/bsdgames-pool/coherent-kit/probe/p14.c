/* bit fields */
struct b { unsigned x : 3; unsigned y : 5; } v;
int g() { v.x = 2; return v.y; }
