/* enum */
enum color { RED, GREEN = 5, BLUE };
enum color c = BLUE;
int g() { return c == BLUE; }
