; ModuleID = 'tests/array_addition/arr_addition.c'
source_filename = "tests/array_addition/arr_addition.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local i32 @arr_addition(i32 noundef %n, i32 noundef %m) #0 {
entry:
  %n.addr = alloca i32, align 4
  %m.addr = alloca i32, align 4
  %arr_result = alloca [10 x [5 x i32]], align 16
  %result = alloca i32, align 4
  %idx = alloca i32, align 4
  %temp = alloca i32, align 4
  store i32 %n, ptr %n.addr, align 4
  store i32 %m, ptr %m.addr, align 4
  %0 = load i32, ptr %m.addr, align 4
  %arrayidx = getelementptr inbounds [10 x [5 x i32]], ptr %arr_result, i64 0, i64 0
  %arrayidx1 = getelementptr inbounds [5 x i32], ptr %arrayidx, i64 0, i64 0
  store i32 %0, ptr %arrayidx1, align 16
  %1 = load i32, ptr %n.addr, align 4
  %arrayidx2 = getelementptr inbounds [10 x [5 x i32]], ptr %arr_result, i64 0, i64 0
  %arrayidx3 = getelementptr inbounds [5 x i32], ptr %arrayidx2, i64 0, i64 1
  store i32 %1, ptr %arrayidx3, align 4
  %arrayidx4 = getelementptr inbounds [10 x [5 x i32]], ptr %arr_result, i64 0, i64 0
  %arrayidx5 = getelementptr inbounds [5 x i32], ptr %arrayidx4, i64 0, i64 0
  %2 = load i32, ptr %arrayidx5, align 16
  %arrayidx6 = getelementptr inbounds [10 x [5 x i32]], ptr %arr_result, i64 0, i64 0
  %arrayidx7 = getelementptr inbounds [5 x i32], ptr %arrayidx6, i64 0, i64 1
  %3 = load i32, ptr %arrayidx7, align 4
  %add = add nsw i32 %2, %3
  store i32 %add, ptr %temp, align 4
  %4 = load i32, ptr %temp, align 4
  ret i32 %4
}

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
