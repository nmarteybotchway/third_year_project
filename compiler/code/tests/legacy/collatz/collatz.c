// MiniC program to test a function that takes the number of steps for 
// the collatz conjecture to hold

extern int print_int(int X);

int collatz(int x){
  int answer;
  answer = 0;

  if (x <= 0){
    return -1;
  }

  while (true){
    if (x == 1){
      return answer;
    }

    if (x % 2 == 0){
      x = x / 2;
    } else {
      x = 3 * x + 1;
    }

    answer = answer + 1;
  }

  return -1;
}