; ModuleID = 'global_array.c'
source_filename = "global_array.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

@b = global [10 x [10 x i32]] zeroinitializer, align 16
@a = global [10 x i32] zeroinitializer, align 16

; Function Attrs: noinline nounwind optnone
define dso_local i32 @init_arrays() #0 {
entry:
  %i = alloca i32, align 4
  %j = alloca i32, align 4
  store i32 0, ptr %i, align 4
  store i32 0, ptr %j, align 4
  br label %while.cond

while.cond:                                       ; preds = %while.end, %entry
  %0 = load i32, ptr %i, align 4
  %cmp = icmp slt i32 %0, 10
  br i1 %cmp, label %while.body, label %while.end12

while.body:                                       ; preds = %while.cond
  store i32 0, ptr %j, align 4
  br label %while.cond1

while.cond1:                                      ; preds = %while.body3, %while.body
  %1 = load i32, ptr %j, align 4
  %cmp2 = icmp slt i32 %1, 10
  br i1 %cmp2, label %while.body3, label %while.end

while.body3:                                      ; preds = %while.cond1
  %2 = load i32, ptr %i, align 4
  %add = add nsw i32 %2, 1
  %3 = load i32, ptr %j, align 4
  %add4 = add nsw i32 %3, 1
  %mul = mul nsw i32 %add, %add4
  %4 = load i32, ptr %i, align 4
  %idxprom = sext i32 %4 to i64
  %arrayidx = getelementptr inbounds [10 x [10 x i32]], ptr @b, i64 0, i64 %idxprom
  %5 = load i32, ptr %j, align 4
  %idxprom5 = sext i32 %5 to i64
  %arrayidx6 = getelementptr inbounds [10 x i32], ptr %arrayidx, i64 0, i64 %idxprom5
  store i32 %mul, ptr %arrayidx6, align 4
  %6 = load i32, ptr %j, align 4
  %add7 = add nsw i32 %6, 1
  store i32 %add7, ptr %j, align 4
  br label %while.cond1, !llvm.loop !2

while.end:                                        ; preds = %while.cond1
  %7 = load i32, ptr %i, align 4
  %add8 = add nsw i32 %7, 1
  %8 = load i32, ptr %i, align 4
  %idxprom9 = sext i32 %8 to i64
  %arrayidx10 = getelementptr inbounds [10 x i32], ptr @a, i64 0, i64 %idxprom9
  store i32 %add8, ptr %arrayidx10, align 4
  %9 = load i32, ptr %i, align 4
  %add11 = add nsw i32 %9, 1
  store i32 %add11, ptr %i, align 4
  br label %while.cond, !llvm.loop !4

while.end12:                                      ; preds = %while.cond
  ret i32 0
}

; Function Attrs: noinline nounwind optnone
define dso_local i32 @vector_weighted_total() #0 {
entry:
  %total = alloca i32, align 4
  %i = alloca i32, align 4
  %j = alloca i32, align 4
  %call = call i32 @init_arrays()
  store i32 0, ptr %i, align 4
  store i32 0, ptr %j, align 4
  store i32 0, ptr %total, align 4
  br label %while.cond

while.cond:                                       ; preds = %while.end, %entry
  %0 = load i32, ptr %i, align 4
  %cmp = icmp slt i32 %0, 10
  br i1 %cmp, label %while.body, label %while.end10

while.body:                                       ; preds = %while.cond
  store i32 0, ptr %j, align 4
  br label %while.cond1

while.cond1:                                      ; preds = %while.body3, %while.body
  %1 = load i32, ptr %j, align 4
  %cmp2 = icmp slt i32 %1, 10
  br i1 %cmp2, label %while.body3, label %while.end

while.body3:                                      ; preds = %while.cond1
  %2 = load i32, ptr %total, align 4
  %3 = load i32, ptr %i, align 4
  %idxprom = sext i32 %3 to i64
  %arrayidx = getelementptr inbounds [10 x i32], ptr @a, i64 0, i64 %idxprom
  %4 = load i32, ptr %arrayidx, align 4
  %5 = load i32, ptr %i, align 4
  %idxprom4 = sext i32 %5 to i64
  %arrayidx5 = getelementptr inbounds [10 x [10 x i32]], ptr @b, i64 0, i64 %idxprom4
  %6 = load i32, ptr %j, align 4
  %idxprom6 = sext i32 %6 to i64
  %arrayidx7 = getelementptr inbounds [10 x i32], ptr %arrayidx5, i64 0, i64 %idxprom6
  %7 = load i32, ptr %arrayidx7, align 4
  %mul = mul nsw i32 %4, %7
  %add = add nsw i32 %2, %mul
  store i32 %add, ptr %total, align 4
  %8 = load i32, ptr %j, align 4
  %add8 = add nsw i32 %8, 1
  store i32 %add8, ptr %j, align 4
  br label %while.cond1, !llvm.loop !5

while.end:                                        ; preds = %while.cond1
  %9 = load i32, ptr %i, align 4
  %add9 = add nsw i32 %9, 1
  store i32 %add9, ptr %i, align 4
  br label %while.cond, !llvm.loop !6

while.end10:                                      ; preds = %while.cond
  %10 = load i32, ptr %total, align 4
  ret i32 %10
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
!6 = distinct !{!6, !3}
