#include <iostream>
#include <cstdio>

// clang++ driver.cpp output.ll -o atzl

#ifdef _WIN32
#define DLLEXPORT __declspec(dllexport)
#else
#define DLLEXPORT
#endif

extern "C" DLLEXPORT int print_int(int X) {
  fprintf(stderr, "%d\n", X);
  return 0;
}

extern "C" DLLEXPORT float print_float(float X) {
  fprintf(stderr, "%f\n", X);
  return 0;
}

extern "C" int atzl(int n);

int main() {
  const int result = atzl(19);
  if (result != 2) {
    std::cout << "FAILED Result: expected 2, got " << result << '\n';
    return 1;
  }

  std::cout << "PASSED Result: " << result << '\n';
  return 0;
}
