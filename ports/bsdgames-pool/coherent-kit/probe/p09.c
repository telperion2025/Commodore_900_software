/* struct passed and returned by value */
struct s { int a; long b; };
struct s f(v) struct s v; { v.a++; return v; }
