int f(void) {
  int x;
  int a[2];
  return (x = a[1] = 3) * 10 + (x == a[1]);
}
