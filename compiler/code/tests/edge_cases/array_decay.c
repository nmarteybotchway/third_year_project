int g(int a[2][3]) { return a[1][2]; }
int f(void) {
  int a[4][3];
  a[1][2] = 9;
  return g(a);
}
