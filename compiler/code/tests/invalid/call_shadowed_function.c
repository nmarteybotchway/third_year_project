int g(void) {
  return 4;
}

int f(void) {
  int g;
  g = 1;
  {
    return g();
  }
}
