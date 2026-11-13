#include <iostream>
#include <cstdio>
#include <vector>

// clang++ driver.cpp While.ll -o while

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
    int collatz(int x);
}

int main() {
  std::vector<int> expectedResults = 
    {0, 1, 7, 2, 5, 8, 16, 3, 19, 6};

  for (int i = 1; i < 11; ++i){
    std::cout << "INPUT : x = " << i << "\n";
    std::cout << "EXPECTED: collatz(" << i << ") = " << expectedResults[i  - 1] << "\n";
    std::cout << "ACTUAL: collatz(" << i << ") = " << collatz(i) << "\n";
  }

  return 0;
}