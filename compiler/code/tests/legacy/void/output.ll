; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define void @Void() {
entry:
  %0 = call i32 @print_int(i32 0)
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %result.0 = phi i32 [ 0, %entry ], [ %addtmp, %while.body ]
  %slttmp = icmp slt i32 %result.0, 10
  br i1 %slttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %addtmp = add i32 %result.0, 1
  %1 = call i32 @print_int(i32 %addtmp)
  br label %while.cond

while.end:                                        ; preds = %while.cond
  ret void
}
