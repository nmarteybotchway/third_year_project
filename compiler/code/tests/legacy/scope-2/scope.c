extern void print_int(int x);

int nested_scope(){
  int a;
  a = 0;
  print_int(a);
  {
    int a;
    a = 1;
    {
      int a;
      a = 2;
      print_int(a);
    }
    print_int(a);
  }
  print_int(a);

  return 0;
}

