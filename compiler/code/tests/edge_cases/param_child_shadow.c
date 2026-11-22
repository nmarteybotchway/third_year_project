int g(int x) {
  {
    int x;
    x = 3;
  }
  return x;
}
int f(void) { return g(14); }
