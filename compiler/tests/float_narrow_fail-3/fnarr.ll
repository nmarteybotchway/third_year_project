; ModuleID = 'fnarr.c'
source_filename = "fnarr.c"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-unknown-linux-gnu"

; Function Attrs: noinline nounwind optnone
define dso_local i32 @addition(float noundef %n, float noundef %m) #0 {
entry:
  %n.addr = alloca float, align 4
  %m.addr = alloca float, align 4
  %result = alloca float, align 4
  store float %n, ptr %n.addr, align 4
  store float %m, ptr %m.addr, align 4
  %0 = load float, ptr %n.addr, align 4
  %1 = load float, ptr %m.addr, align 4
  %add = fadd float %0, %1
  store float %add, ptr %result, align 4
  %2 = load float, ptr %n.addr, align 4
  %cmp = fcmp oeq float %2, 4.000000e+00
  br i1 %cmp, label %if.then, label %if.else

if.then:                                          ; preds = %entry
  %3 = load float, ptr %n.addr, align 4
  %4 = load float, ptr %m.addr, align 4
  %add1 = fadd float %3, %4
  %conv = fptosi float %add1 to i32
  %call = call i32 @print_int(i32 noundef %conv)
  br label %if.end

if.else:                                          ; preds = %entry
  %5 = load float, ptr %n.addr, align 4
  %6 = load float, ptr %m.addr, align 4
  %mul = fmul float %5, %6
  %conv2 = fptosi float %mul to i32
  %call3 = call i32 @print_int(i32 noundef %conv2)
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then
  %7 = load float, ptr %result, align 4
  %conv4 = fptosi float %7 to i32
  ret i32 %conv4
}

declare i32 @print_int(i32 noundef) #1

attributes #0 = { noinline nounwind optnone "min-legal-vector-width"="0" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }
attributes #1 = { "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-features"="+cx8,+mmx,+sse,+sse2,+x87" }

!llvm.module.flags = !{!0}
!llvm.ident = !{!1}

!0 = !{i32 1, !"wchar_size", i32 4}
!1 = !{!"clang version 21.1.0"}
