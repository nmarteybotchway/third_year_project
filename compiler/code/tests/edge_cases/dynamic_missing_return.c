int effects;

int maybe_return(int x) {
  if (x) {
    return 7;
  }
  effects = 6;
}

int f(void) {
  maybe_return(0);
  return effects + maybe_return(1);
}
