int calls;
int tick(int value) {
  calls = calls + 1;
  return value;
}
int f(void) {
  int answer;
  calls = 0;
  answer = (tick(0) || (tick(1) && tick(0))) && tick(1);
  return calls * 10 + answer;
}
