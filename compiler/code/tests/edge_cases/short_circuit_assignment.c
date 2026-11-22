int f(void) {
  int x;
  x = 3;
  false && (x = 8);
  true || (x = 9);
  return x;
}
