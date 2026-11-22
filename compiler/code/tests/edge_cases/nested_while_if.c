int f(void) {
  int i;
  i = 0;
  while (i < 4)
    if (i < 2) {
      i = i + 1;
    } else {
      i = i + 2;
    }
  return i;
}
