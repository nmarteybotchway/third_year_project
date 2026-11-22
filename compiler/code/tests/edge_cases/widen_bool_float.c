int g(float x) {
  if (x > 0.5) {
    return 8;
  }
  return 2;
}
int f(void) { return g(true); }
