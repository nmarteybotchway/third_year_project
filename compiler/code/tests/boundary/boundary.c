extern int no_args_explicit(void);
extern int no_args_empty();
int global_value;

void empty() {
}

int empty_stmt() {
  ;
  return 1;
}

int no_params() {
  return 42;
}

int add(int x, int y) {
  return x + y;
}

void explicit_void(void) {
  return;
}

int unary_test(bool flag) {
  int x;
  x = -!-1;
  return x;
}

int precedence() {
  int x;
  x = (1 + 2) * 3;
  return x;
}

int chained() {
  int a;
  int b;
  a = b = 10;
  return a;
}

int caller_no_args() {
  return no_params();
}

int caller_multiple_args(int x, int y) {
  return add(x, y);
}

int nested() {
  return add(no_params(), add(1, 2));
}

bool logic_test(int x, int y) {
  return x < y && x != 0 || y == 10;
}

int control_test(int x) {
  while (x > 0) {
    if (x == 1) {
      return x;
    } else {
      x = x - 1;
    }
  }

  return 0;
}

void empty_while_body(int x) {
  while (x)
    ;
}

int all_operators(int a, int b) {
  int value;
  value = a || b && a == b != a < b <= a > b >= a +
          b - a * b / a % b;
  return add(nested(), add(a, b));
}
