extern int g(int x[2][3]);
int g(int x[4][3]) { return 0; }
int f(void) {
  int a[1][3];
  return g(a);
}
