int a[2][3][4];
int twice(int i) { return i * 2; }
int f(void) {
  a[1][2][3] = 17;
  a[1][twice(1)][1 + 1] = 6;
  if (a[0][2][3] || a[1][2][2] != 6) {
    return 0;
  }
  return a[1][2][3];
}
