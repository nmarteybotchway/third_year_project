; ModuleID = 'tests/pi/pi.c'
source_filename = "tests/pi/pi.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local float @pi() #0 {
entry:
  %flag = alloca i32, align 4
  %PI = alloca float, align 4
  %i = alloca i32, align 4
  store i32 1, ptr %flag, align 4
  store float 3.000000e+00, ptr %PI, align 4
  store i32 2, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %if.end, %entry
  %0 = load i32, ptr %i, align 4
  %cmp = icmp slt i32 %0, 100
  br i1 %cmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %1 = load i32, ptr %flag, align 4
  %tobool = icmp ne i32 %1, 0
  br i1 %tobool, label %if.then, label %if.else

if.then:                                          ; preds = %while.body
  %2 = load float, ptr %PI, align 4
  %conv = fpext float %2 to double
  %3 = load i32, ptr %i, align 4
  %4 = load i32, ptr %i, align 4
  %add = add nsw i32 %4, 1
  %mul = mul nsw i32 %3, %add
  %5 = load i32, ptr %i, align 4
  %add1 = add nsw i32 %5, 2
  %mul2 = mul nsw i32 %mul, %add1
  %conv3 = sitofp i32 %mul2 to double
  %div = fdiv double 4.000000e+00, %conv3
  %add4 = fadd double %conv, %div
  %conv5 = fptrunc double %add4 to float
  store float %conv5, ptr %PI, align 4
  br label %if.end

if.else:                                          ; preds = %while.body
  %6 = load float, ptr %PI, align 4
  %conv6 = fpext float %6 to double
  %7 = load i32, ptr %i, align 4
  %8 = load i32, ptr %i, align 4
  %add7 = add nsw i32 %8, 1
  %mul8 = mul nsw i32 %7, %add7
  %9 = load i32, ptr %i, align 4
  %add9 = add nsw i32 %9, 2
  %mul10 = mul nsw i32 %mul8, %add9
  %conv11 = sitofp i32 %mul10 to double
  %div12 = fdiv double 4.000000e+00, %conv11
  %sub = fsub double %conv6, %div12
  %conv13 = fptrunc double %sub to float
  store float %conv13, ptr %PI, align 4
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then
  %10 = load i32, ptr %flag, align 4
  %tobool14 = icmp ne i32 %10, 0
  %lnot = xor i1 %tobool14, true
  %lnot.ext = zext i1 %lnot to i32
  store i32 %lnot.ext, ptr %flag, align 4
  %11 = load i32, ptr %i, align 4
  %add15 = add nsw i32 %11, 2
  store i32 %add15, ptr %i, align 4
  br label %while.cond, !llvm.loop !2

while.end:                                        ; preds = %while.cond
  %12 = load float, ptr %PI, align 4
  ret float %12
}

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
!2 = distinct !{!2, !3}
!3 = !{!"llvm.loop.mustprogress"}
