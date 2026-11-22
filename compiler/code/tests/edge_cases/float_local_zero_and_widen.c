int f(void) {
  float a[2][2][2];
  a[1][1][1] = 8;
  if (a[0][1][1] != 0.0 || a[1][1][1] != 8.0) {
    return 0;
  }
  return 8;
}
