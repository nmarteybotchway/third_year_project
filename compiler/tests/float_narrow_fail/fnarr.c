// MiniC program to test addition
extern int print_int(int X) { return X; };

int addition(float n, float m){
	float result;
	result = n + m;
  

  if(n == 4) {
    print_int(n+m);
  }
  else {
    print_int(n*m);
  }

  return result;
}

int main() {}