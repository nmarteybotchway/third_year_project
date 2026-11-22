int g(int a[2][3]) { return a[1][0]; }
int f(void) {
  int a[2][4];
  return g(a);
}
