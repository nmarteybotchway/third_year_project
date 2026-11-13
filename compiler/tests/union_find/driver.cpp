#include <iostream>
#include <cstdio>

// clang++ driver.cpp addition.ll -o add

#ifdef _WIN32
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

extern "C" DLLEXPORT int print_int(int X) {
  fprintf(stderr, "%d\n", X);
  return 0;
}

extern "C" {
    int union_find(int i, int n, int m, int connections[20]);
}

int main() {
    int connections[20];
    
    connections[0] = 0;
    connections[1] = 1;
    connections[2] = 3;
    connections[3] = 3;
    connections[4] = 4;
    connections[5] = 1;
    connections[6] = 6;
    connections[7] = 4;
    connections[8] = 1;
    connections[9] = 9;

    if(union_find(1, 10, 10, connections) == 8) 
      std::cout << "PASSED Result: union_find(1, 10, 10, connections) == 8" << std::endl;
  	else 
  	  std::cout << "FAILED Result:   Expected = union_find(1, 10, 10, connections) == 8 || Actual =" << union_find(1, 10, 10, connections) << std::endl;
}