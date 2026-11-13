; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define float @addition(i32 %n, i32 %m) {
entry:
  %addtmp = add i32 %m, %n
  %eqtmp = icmp eq i32 %n, 4
  br i1 %eqtmp, label %if.then, label %if.else

if.then:                                          ; preds = %entry
  %addtmp8 = add i32 %m, 4
  %0 = call i32 @print_int(i32 %addtmp8)
  br label %if.end

if.else:                                          ; preds = %entry
  %multmp = mul i32 %m, %n
  %1 = call i32 @print_int(i32 %multmp)
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then
  %2 = call i32 @print_int(i32 %addtmp)
  %return_int_to_float_cast = sitofp i32 %2 to float
  ret float %return_int_to_float_cast
}
