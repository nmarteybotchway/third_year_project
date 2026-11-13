; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

@test = common global i32 0, align 4
@f = common global float 0.000000e+00, align 4
@b = common global i32 0, align 4

declare i32 @print_int(i32)

define i32 @While(i32 %n) {
entry:
  store i32 12, ptr @test, align 4
  %0 = call i32 @print_int(i32 12)
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %result.0 = phi i32 [ 0, %entry ], [ %addtmp, %while.body ]
  %slttmp = icmp slt i32 %result.0, 10
  br i1 %slttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %addtmp = add i32 %result.0, 1
  br label %while.cond

while.end:                                        ; preds = %while.cond
  ret i32 %result.0
}
