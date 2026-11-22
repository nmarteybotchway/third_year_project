extern int g(void);
int f(void) { return g(); }
int g(void) { return 3; }
