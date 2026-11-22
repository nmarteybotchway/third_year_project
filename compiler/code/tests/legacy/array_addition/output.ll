; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @arr_addition(i32 %n, i32 %m) {
entry:
  %addtmp = add i32 %m, %n
  ret i32 %addtmp
}
