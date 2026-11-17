; ModuleID = 'mini-c'
source_filename = "mini-c"

declare i32 @print_int(i32)

define i32 @addition(i32 %0, i32 %1) {
entry:
  %n = alloca i32, align 4
  store i32 %0, ptr %n, align 4
  %m = alloca i32, align 4
  store i32 %1, ptr %m, align 4
  %result = alloca i32, align 4
  %n.value = load i32, ptr %n, align 4
  %m.value = load i32, ptr %m, align 4
  %addtmp = add i32 %n.value, %m.value
  store i32 %addtmp, ptr %result, align 4
  %n.value1 = load i32, ptr %n, align 4
  %cmptmp = icmp eq i32 %n.value1, 4
  br i1 %cmptmp, label %if.then, label %if.else

if.then:                                          ; preds = %entry
  %n.value2 = load i32, ptr %n, align 4
  %m.value3 = load i32, ptr %m, align 4
  %addtmp4 = add i32 %n.value2, %m.value3
  %calltmp = call i32 @print_int(i32 %addtmp4)
  br label %if.end

if.else:                                          ; preds = %entry
  %n.value5 = load i32, ptr %n, align 4
  %m.value6 = load i32, ptr %m, align 4
  %multmp = mul i32 %n.value5, %m.value6
  %calltmp7 = call i32 @print_int(i32 %multmp)
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then
  %result.value = load i32, ptr %result, align 4
  ret i32 %result.value
}
