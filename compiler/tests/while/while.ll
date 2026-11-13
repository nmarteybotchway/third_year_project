; ModuleID = 'tests/while/while.c'
source_filename = "tests/while/while.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

@test = global i32 0, align 4
@f = global float 0.000000e+00, align 4
@b = global i32 0, align 4

; Function Attrs: noinline nounwind optnone
define dso_local i32 @While(i32 noundef %n) #0 {
entry:
  %n.addr = alloca i32, align 4
  %result = alloca i32, align 4
  store i32 %n, ptr %n.addr, align 4
  store i32 12, ptr @test, align 4
  store i32 0, ptr %result, align 4
  %0 = load i32, ptr @test, align 4
  %call = call i32 @print_int(i32 noundef %0)
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %1 = load i32, ptr %result, align 4
  %cmp = icmp slt i32 %1, 10
  br i1 %cmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %2 = load i32, ptr %result, align 4
  %add = add nsw i32 %2, 1
  store i32 %add, ptr %result, align 4
  br label %while.cond, !llvm.loop !2

while.end:                                        ; preds = %while.cond
  %3 = load i32, ptr %result, align 4
  ret i32 %3
}

declare i32 @print_int(i32 noundef) #1

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }
attributes #1 = { "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
!2 = distinct !{!2, !3}
!3 = !{!"llvm.loop.mustprogress"}
