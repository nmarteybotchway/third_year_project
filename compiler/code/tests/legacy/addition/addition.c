int f() {
  { int a; a = 1; }
  return a;   // a is out of scope here, so this must error
}