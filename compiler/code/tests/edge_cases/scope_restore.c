int g;
int f(void) {
  g = 1;
  {
    int g;
    g = 10;
    {
      int g;
      g = 20;
    }
    if (g != 10) {
      return 0;
    }
  }
  return g;
}
