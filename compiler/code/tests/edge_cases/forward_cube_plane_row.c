int row(int a[4]) {
  a[3] = 11;
  return 0;
}
int plane(int a[3][4]) { return row(a[2]); }
int cube(int a[2][3][4]) { return plane(a[1]); }
int f(void) {
  int a[2][3][4];
  cube(a);
  return a[1][2][3];
}
