// Compile only. The subscript literal cannot be represented as a MiniC int.
int f(void) {
  int a[2];
  return a[4294967296];
}
