/* local static array init, char array from string */
int g() { static char b[] = "hello"; char c[6]; return b[0] + sizeof(c); }
