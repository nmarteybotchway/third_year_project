// MiniC program to test addition
extern float print_int(int X);

int addition(int n, int m){
	int result;
	result = n + m;
  

  if(n == 4) {
    print_int(n+m);
  }
  else {
    print_int(n*m);
  }

  return print_int(result);
}

