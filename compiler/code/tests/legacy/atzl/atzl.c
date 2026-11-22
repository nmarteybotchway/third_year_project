// MiniC program to test addition
extern int print_int(int X);

int atzl(int n){
  if (n < 10) {
    return n;
  } else {
    while (1){
      if (n % 10 == 0){
        return atzl(n / 10);
      } else {
        n = n + 1;
      }
    }
  }
}

