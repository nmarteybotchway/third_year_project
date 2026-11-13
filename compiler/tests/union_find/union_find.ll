; ModuleID = 'union_find.c'
source_filename = "union_find.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

@numSets = global i32 0, align 4
@MAX_SETS = global i32 0, align 4

; Function Attrs: noinline nounwind optnone
define dso_local i32 @find(i32 noundef %i, ptr noundef %parent) #0 {
entry:
  %retval = alloca i32, align 4
  %i.addr = alloca i32, align 4
  %parent.addr = alloca ptr, align 8
  store i32 %i, ptr %i.addr, align 4
  store ptr %parent, ptr %parent.addr, align 8
  %0 = load i32, ptr %i.addr, align 4
  %1 = load ptr, ptr %parent.addr, align 8
  %2 = load i32, ptr %i.addr, align 4
  %idxprom = sext i32 %2 to i64
  %arrayidx = getelementptr inbounds i32, ptr %1, i64 %idxprom
  %3 = load i32, ptr %arrayidx, align 4
  %cmp = icmp eq i32 %0, %3
  br i1 %cmp, label %if.then, label %if.else

if.then:                                          ; preds = %entry
  %4 = load i32, ptr %i.addr, align 4
  store i32 %4, ptr %retval, align 4
  br label %return

if.else:                                          ; preds = %entry
  %5 = load ptr, ptr %parent.addr, align 8
  %6 = load i32, ptr %i.addr, align 4
  %idxprom1 = sext i32 %6 to i64
  %arrayidx2 = getelementptr inbounds i32, ptr %5, i64 %idxprom1
  %7 = load i32, ptr %arrayidx2, align 4
  %8 = load ptr, ptr %parent.addr, align 8
  %call = call i32 @find(i32 noundef %7, ptr noundef %8)
  %9 = load ptr, ptr %parent.addr, align 8
  %10 = load i32, ptr %i.addr, align 4
  %idxprom3 = sext i32 %10 to i64
  %arrayidx4 = getelementptr inbounds i32, ptr %9, i64 %idxprom3
  store i32 %call, ptr %arrayidx4, align 4
  store i32 %call, ptr %retval, align 4
  br label %return

return:                                           ; preds = %if.else, %if.then
  %11 = load i32, ptr %retval, align 4
  ret i32 %11
}

; Function Attrs: noinline nounwind optnone
define dso_local void @unite(i32 noundef %i, i32 noundef %j, ptr noundef %parent) #0 {
entry:
  %i.addr = alloca i32, align 4
  %j.addr = alloca i32, align 4
  %parent.addr = alloca ptr, align 8
  %x = alloca i32, align 4
  %y = alloca i32, align 4
  store i32 %i, ptr %i.addr, align 4
  store i32 %j, ptr %j.addr, align 4
  store ptr %parent, ptr %parent.addr, align 8
  %0 = load i32, ptr %i.addr, align 4
  %1 = load ptr, ptr %parent.addr, align 8
  %call = call i32 @find(i32 noundef %0, ptr noundef %1)
  store i32 %call, ptr %x, align 4
  %2 = load i32, ptr %j.addr, align 4
  %3 = load ptr, ptr %parent.addr, align 8
  %call1 = call i32 @find(i32 noundef %2, ptr noundef %3)
  store i32 %call1, ptr %y, align 4
  %4 = load i32, ptr %x, align 4
  %5 = load i32, ptr %y, align 4
  %cmp = icmp ne i32 %4, %5
  br i1 %cmp, label %if.then, label %if.end6

if.then:                                          ; preds = %entry
  %6 = load i32, ptr %x, align 4
  %7 = load i32, ptr %y, align 4
  %cmp2 = icmp slt i32 %6, %7
  br i1 %cmp2, label %if.then3, label %if.else

if.then3:                                         ; preds = %if.then
  %8 = load i32, ptr %y, align 4
  %9 = load ptr, ptr %parent.addr, align 8
  %10 = load i32, ptr %x, align 4
  %idxprom = sext i32 %10 to i64
  %arrayidx = getelementptr inbounds i32, ptr %9, i64 %idxprom
  store i32 %8, ptr %arrayidx, align 4
  br label %if.end

if.else:                                          ; preds = %if.then
  %11 = load i32, ptr %x, align 4
  %12 = load ptr, ptr %parent.addr, align 8
  %13 = load i32, ptr %y, align 4
  %idxprom4 = sext i32 %13 to i64
  %arrayidx5 = getelementptr inbounds i32, ptr %12, i64 %idxprom4
  store i32 %11, ptr %arrayidx5, align 4
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then3
  %14 = load i32, ptr @numSets, align 4
  %sub = sub nsw i32 %14, 1
  store i32 %sub, ptr @numSets, align 4
  br label %if.end6

if.end6:                                          ; preds = %if.end, %entry
  ret void
}

; Function Attrs: noinline nounwind optnone
define dso_local i32 @union_find(i32 noundef %i, i32 noundef %n, i32 noundef %m, ptr noundef %connections) #0 {
entry:
  %retval = alloca i32, align 4
  %i.addr = alloca i32, align 4
  %n.addr = alloca i32, align 4
  %m.addr = alloca i32, align 4
  %connections.addr = alloca ptr, align 8
  %parent = alloca [101 x i32], align 16
  %idx = alloca i32, align 4
  %y = alloca i32, align 4
  store i32 %i, ptr %i.addr, align 4
  store i32 %n, ptr %n.addr, align 4
  store i32 %m, ptr %m.addr, align 4
  store ptr %connections, ptr %connections.addr, align 8
  store i32 -57, ptr %i.addr, align 4
  %0 = load i32, ptr %i.addr, align 4
  %call = call i32 @print_int(i32 noundef %0)
  store i32 100, ptr @MAX_SETS, align 4
  %1 = load i32, ptr %i.addr, align 4
  %call1 = call i32 @print_int(i32 noundef %1)
  %2 = load i32, ptr %n.addr, align 4
  %3 = load i32, ptr @MAX_SETS, align 4
  %cmp = icmp sgt i32 %2, %3
  br i1 %cmp, label %if.then, label %if.end

if.then:                                          ; preds = %entry
  store i32 -1, ptr %retval, align 4
  br label %return

if.end:                                           ; preds = %entry
  %4 = load i32, ptr %n.addr, align 4
  store i32 %4, ptr @numSets, align 4
  store i32 0, ptr %idx, align 4
  br label %while.cond

while.cond:                                       ; preds = %while.body, %if.end
  %5 = load i32, ptr %idx, align 4
  %6 = load i32, ptr %m.addr, align 4
  %cmp2 = icmp slt i32 %5, %6
  br i1 %cmp2, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %7 = load i32, ptr %idx, align 4
  %8 = load ptr, ptr %connections.addr, align 8
  %9 = load i32, ptr %idx, align 4
  %idxprom = sext i32 %9 to i64
  %arrayidx = getelementptr inbounds i32, ptr %8, i64 %idxprom
  %10 = load i32, ptr %arrayidx, align 4
  %arraydecay = getelementptr inbounds [101 x i32], ptr %parent, i64 0, i64 0
  call void @unite(i32 noundef %7, i32 noundef %10, ptr noundef %arraydecay)
  br label %while.cond, !llvm.loop !2

while.end:                                        ; preds = %while.cond
  %11 = load i32, ptr @numSets, align 4
  %call3 = call i32 @print_int(i32 noundef %11)
  %12 = load i32, ptr %i.addr, align 4
  %arraydecay4 = getelementptr inbounds [101 x i32], ptr %parent, i64 0, i64 0
  %call5 = call i32 @find(i32 noundef %12, ptr noundef %arraydecay4)
  store i32 %call5, ptr %retval, align 4
  br label %return

return:                                           ; preds = %while.end, %if.then
  %13 = load i32, ptr %retval, align 4
  ret i32 %13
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
