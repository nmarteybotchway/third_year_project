; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare void @print_int(i32)

define i32 @nested_scope() {
entry:
  call void @print_int(i32 0)
  call void @print_int(i32 2)
  call void @print_int(i32 1)
  call void @print_int(i32 0)
  ret i32 0
}
