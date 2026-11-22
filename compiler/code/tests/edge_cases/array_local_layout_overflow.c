int f(void) {
  // The byte count fits in a signed 64-bit offset, but the bit count is 2^64.
  int a[536870912][1073741824];
  return 0;
}
