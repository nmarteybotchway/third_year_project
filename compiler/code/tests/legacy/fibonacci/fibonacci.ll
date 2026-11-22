; ModuleID = 'fibonacci.c'
source_filename = "fibonacci.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local i32 @fibonacci(i32 noundef %n) #0 {
entry:
  %n.addr = alloca i32, align 4
  %first = alloca i32, align 4
  %second = alloca i32, align 4
  %next = alloca i32, align 4
  %c = alloca i32, align 4
  %total = alloca i32, align 4
  store i32 %n, ptr %n.addr, align 4
  %0 = load i32, ptr %n.addr, align 4
  %call = call i32 @print_int(i32 noundef %0)
  store i32 0, ptr %first, align 4
  store i32 1, ptr %second, align 4
  store i32 1, ptr %c, align 4
  store i32 0, ptr %total, align 4
  br label %while.cond

while.cond:                                       ; preds = %if.end, %entry
  %1 = load i32, ptr %c, align 4
  %2 = load i32, ptr %n.addr, align 4
  %cmp = icmp slt i32 %1, %2
  br i1 %cmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %3 = load i32, ptr %c, align 4
  %cmp1 = icmp sle i32 %3, 1
  br i1 %cmp1, label %if.then, label %if.else

if.then:                                          ; preds = %while.body
  %4 = load i32, ptr %c, align 4
  store i32 %4, ptr %next, align 4
  br label %if.end

if.else:                                          ; preds = %while.body
  %5 = load i32, ptr %first, align 4
  %6 = load i32, ptr %second, align 4
  %add = add nsw i32 %5, %6
  store i32 %add, ptr %next, align 4
  %7 = load i32, ptr %second, align 4
  store i32 %7, ptr %first, align 4
  %8 = load i32, ptr %next, align 4
  store i32 %8, ptr %second, align 4
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then
  %9 = load i32, ptr %next, align 4
  %call2 = call i32 @print_int(i32 noundef %9)
  %10 = load i32, ptr %c, align 4
  %add3 = add nsw i32 %10, 1
  store i32 %add3, ptr %c, align 4
  %11 = load i32, ptr %total, align 4
  %12 = load i32, ptr %next, align 4
  %add4 = add nsw i32 %11, %12
  store i32 %add4, ptr %total, align 4
  br label %while.cond, !llvm.loop !2

while.end:                                        ; preds = %while.cond
  %13 = load i32, ptr %total, align 4
  %call5 = call i32 @print_int(i32 noundef %13)
  %14 = load i32, ptr %total, align 4
  ret i32 %14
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
