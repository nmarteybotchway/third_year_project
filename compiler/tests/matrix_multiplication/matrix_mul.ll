; ModuleID = 'matrix_mul.c'
source_filename = "matrix_mul.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local i32 @matrix_mul(ptr noundef %a, ptr noundef %b, ptr noundef %c, i32 noundef %n) #0 {
entry:
  %a.addr = alloca ptr, align 8
  %b.addr = alloca ptr, align 8
  %c.addr = alloca ptr, align 8
  %n.addr = alloca i32, align 4
  %i = alloca i32, align 4
  %j = alloca i32, align 4
  %k = alloca i32, align 4
  store ptr %a, ptr %a.addr, align 8
  store ptr %b, ptr %b.addr, align 8
  store ptr %c, ptr %c.addr, align 8
  store i32 %n, ptr %n.addr, align 4
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %while.end23, %entry
  %0 = load i32, ptr %i, align 4
  %1 = load i32, ptr %n.addr, align 4
  %cmp = icmp slt i32 %0, %1
  br i1 %cmp, label %while.body, label %while.end25

while.body:                                       ; preds = %while.cond
  store i32 0, ptr %j, align 4
  br label %while.cond1

while.cond1:                                      ; preds = %while.end, %while.body
  %2 = load i32, ptr %j, align 4
  %3 = load i32, ptr %n.addr, align 4
  %cmp2 = icmp slt i32 %2, %3
  br i1 %cmp2, label %while.body3, label %while.end23

while.body3:                                      ; preds = %while.cond1
  store i32 0, ptr %k, align 4
  br label %while.cond4

while.cond4:                                      ; preds = %while.body6, %while.body3
  %4 = load i32, ptr %k, align 4
  %5 = load i32, ptr %n.addr, align 4
  %cmp5 = icmp slt i32 %4, %5
  br i1 %cmp5, label %while.body6, label %while.end

while.body6:                                      ; preds = %while.cond4
  %6 = load ptr, ptr %c.addr, align 8
  %7 = load i32, ptr %i, align 4
  %idxprom = sext i32 %7 to i64
  %arrayidx = getelementptr inbounds [10 x float], ptr %6, i64 %idxprom
  %8 = load i32, ptr %j, align 4
  %idxprom7 = sext i32 %8 to i64
  %arrayidx8 = getelementptr inbounds [10 x float], ptr %arrayidx, i64 0, i64 %idxprom7
  %9 = load float, ptr %arrayidx8, align 4
  %10 = load ptr, ptr %a.addr, align 8
  %11 = load i32, ptr %i, align 4
  %idxprom9 = sext i32 %11 to i64
  %arrayidx10 = getelementptr inbounds [10 x float], ptr %10, i64 %idxprom9
  %12 = load i32, ptr %k, align 4
  %idxprom11 = sext i32 %12 to i64
  %arrayidx12 = getelementptr inbounds [10 x float], ptr %arrayidx10, i64 0, i64 %idxprom11
  %13 = load float, ptr %arrayidx12, align 4
  %14 = load ptr, ptr %b.addr, align 8
  %15 = load i32, ptr %k, align 4
  %idxprom13 = sext i32 %15 to i64
  %arrayidx14 = getelementptr inbounds [10 x float], ptr %14, i64 %idxprom13
  %16 = load i32, ptr %j, align 4
  %idxprom15 = sext i32 %16 to i64
  %arrayidx16 = getelementptr inbounds [10 x float], ptr %arrayidx14, i64 0, i64 %idxprom15
  %17 = load float, ptr %arrayidx16, align 4
  %mul = fmul float %13, %17
  %add = fadd float %9, %mul
  %18 = load ptr, ptr %c.addr, align 8
  %19 = load i32, ptr %i, align 4
  %idxprom17 = sext i32 %19 to i64
  %arrayidx18 = getelementptr inbounds [10 x float], ptr %18, i64 %idxprom17
  %20 = load i32, ptr %j, align 4
  %idxprom19 = sext i32 %20 to i64
  %arrayidx20 = getelementptr inbounds [10 x float], ptr %arrayidx18, i64 0, i64 %idxprom19
  store float %add, ptr %arrayidx20, align 4
  %21 = load i32, ptr %k, align 4
  %add21 = add nsw i32 %21, 1
  store i32 %add21, ptr %k, align 4
  br label %while.cond4, !llvm.loop !2

while.end:                                        ; preds = %while.cond4
  %22 = load i32, ptr %j, align 4
  %add22 = add nsw i32 %22, 1
  store i32 %add22, ptr %j, align 4
  br label %while.cond1, !llvm.loop !4

while.end23:                                      ; preds = %while.cond1
  %23 = load i32, ptr %i, align 4
  %add24 = add nsw i32 %23, 1
  store i32 %add24, ptr %i, align 4
  br label %while.cond, !llvm.loop !5

while.end25:                                      ; preds = %while.cond
  ret i32 0
}

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
!2 = distinct !{!2, !3}
!3 = !{!"llvm.loop.mustprogress"}
!4 = distinct !{!4, !3}
!5 = distinct !{!5, !3}
