int f(void) {
  int i;
  int s;
  i = 0;
  s = 0;
  while (i < 3) {
    int a[1];
    s = s + a[0];
    a[0] = 7;
    i = i + 1;
  }
  return s;
}
