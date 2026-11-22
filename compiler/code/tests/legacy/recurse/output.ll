; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @addNumbers(i32 %n) {
entry:
  %netmp.not = icmp eq i32 %n, 0
  br i1 %netmp.not, label %if.end, label %if.then

if.then:                                          ; preds = %entry
  %subtmp = add i32 %n, -1
  %0 = call i32 @addNumbers(i32 %subtmp)
  %addtmp = add i32 %0, %n
  br label %if.end

if.end:                                           ; preds = %entry, %if.then
  %result.0 = phi i32 [ %addtmp, %if.then ], [ 0, %entry ]
  %1 = call i32 @print_int(i32 %result.0)
  ret i32 %result.0
}

define i32 @recursion_driver(i32 %num) {
entry:
  %0 = call i32 @addNumbers(i32 %num)
  ret i32 %0
}
