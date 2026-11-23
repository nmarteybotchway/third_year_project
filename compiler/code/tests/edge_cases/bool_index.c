int select(bool index) {
  int a[2];
  a[false] = 3;
  a[1] = 7;
  return a[index];
}

int f(void) {
  return select(true) + select(false) - 3;
}
