int f(void) {
  int a[2][2][2];
  int high;
  int low;
  high = 2147483647;
  low = -2147483648;
  a[high - 2147483646][low + 2147483647 + 1][high % 2] = 42;
  return a[1][0][1];
}
