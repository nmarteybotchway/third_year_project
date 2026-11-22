int set(int a[3]) {
  a[2] = 7;
  return 0;
}
int set_row(int a[2][3]) { return set(a[1]); }
int f(void) {
  int a[2][3];
  set_row(a);
  return a[1][2];
}