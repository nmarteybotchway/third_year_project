int g(int v) { return v + 1; }
int f(void) {
  int x;
  return g(x = 20);
}
