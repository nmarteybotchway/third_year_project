; ModuleID = 'atzl.c'
source_filename = "atzl.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local i32 @atzl(i32 noundef %n) #0 {
entry:
  %retval = alloca i32, align 4
  %n.addr = alloca i32, align 4
  store i32 %n, ptr %n.addr, align 4
  %0 = load i32, ptr %n.addr, align 4
  %cmp = icmp slt i32 %0, 10
  br i1 %cmp, label %if.then, label %if.else

if.then:                                          ; preds = %entry
  %1 = load i32, ptr %n.addr, align 4
  store i32 %1, ptr %retval, align 4
  br label %return

if.else:                                          ; preds = %entry
  br label %while.body

while.body:                                       ; preds = %if.else, %if.end
  %2 = load i32, ptr %n.addr, align 4
  %rem = srem i32 %2, 10
  %cmp1 = icmp eq i32 %rem, 0
  br i1 %cmp1, label %if.then2, label %if.else3

if.then2:                                         ; preds = %while.body
  %3 = load i32, ptr %n.addr, align 4
  %div = sdiv i32 %3, 10
  %call = call i32 @atzl(i32 noundef %div)
  store i32 %call, ptr %retval, align 4
  br label %return

if.else3:                                         ; preds = %while.body
  %4 = load i32, ptr %n.addr, align 4
  %add = add nsw i32 %4, 1
  store i32 %add, ptr %n.addr, align 4
  br label %if.end

if.end:                                           ; preds = %if.else3
  br label %while.body

return:                                           ; preds = %if.then2, %if.then
  %5 = load i32, ptr %retval, align 4
  ret i32 %5
}

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
