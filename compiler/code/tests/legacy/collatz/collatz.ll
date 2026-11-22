; ModuleID = 'collatz.c'
source_filename = "collatz.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local i32 @collatz(i32 noundef %x) #0 {
entry:
  %retval = alloca i32, align 4
  %x.addr = alloca i32, align 4
  %answer = alloca i32, align 4
  store i32 %x, ptr %x.addr, align 4
  store i32 0, ptr %answer, align 4
  %0 = load i32, ptr %x.addr, align 4
  %cmp = icmp sle i32 %0, 0
  br i1 %cmp, label %if.then, label %if.end

if.then:                                          ; preds = %entry
  store i32 -1, ptr %retval, align 4
  br label %return

if.end:                                           ; preds = %entry
  br label %while.body

while.body:                                       ; preds = %if.end, %if.end6
  %1 = load i32, ptr %x.addr, align 4
  %cmp1 = icmp eq i32 %1, 1
  br i1 %cmp1, label %if.then2, label %if.end3

if.then2:                                         ; preds = %while.body
  %2 = load i32, ptr %answer, align 4
  store i32 %2, ptr %retval, align 4
  br label %return

if.end3:                                          ; preds = %while.body
  %3 = load i32, ptr %x.addr, align 4
  %rem = srem i32 %3, 2
  %cmp4 = icmp eq i32 %rem, 0
  br i1 %cmp4, label %if.then5, label %if.else

if.then5:                                         ; preds = %if.end3
  %4 = load i32, ptr %x.addr, align 4
  %div = sdiv i32 %4, 2
  store i32 %div, ptr %x.addr, align 4
  br label %if.end6

if.else:                                          ; preds = %if.end3
  %5 = load i32, ptr %x.addr, align 4
  %mul = mul nsw i32 3, %5
  %add = add nsw i32 %mul, 1
  store i32 %add, ptr %x.addr, align 4
  br label %if.end6

if.end6:                                          ; preds = %if.else, %if.then5
  %6 = load i32, ptr %answer, align 4
  %add7 = add nsw i32 %6, 1
  store i32 %add7, ptr %answer, align 4
  br label %while.body

return:                                           ; preds = %if.then2, %if.then
  %7 = load i32, ptr %retval, align 4
  ret i32 %7
}

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
