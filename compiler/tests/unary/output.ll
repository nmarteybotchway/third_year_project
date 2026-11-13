; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

declare float @print_float(float)

define float @unary(i32 %n, float %m) {
entry:
  %expr_sitofp_tmp_l-r = sitofp i32 %n to float
  %faddtmp = fadd float %m, %expr_sitofp_tmp_l-r
  %0 = call float @print_float(float %faddtmp)
  %unary_float-double_cast = fpext float %m to double
  %expr_sitofp_tmp_l-r11 = sitofp i32 %n to double
  %faddtmp12 = fsub double %expr_sitofp_tmp_l-r11, %unary_float-double_cast
  %assignment_trunc = fptrunc double %faddtmp12 to float
  %1 = call float @print_float(float %assignment_trunc)
  %faddtmp23 = fadd double %expr_sitofp_tmp_l-r11, %unary_float-double_cast
  %assignment_trunc24 = fptrunc double %faddtmp23 to float
  %2 = call float @print_float(float %assignment_trunc24)
  %multmp = sub i32 0, %n
  %expr_sitofp_tmp_l-r33 = sitofp i32 %multmp to double
  %faddtmp34 = fsub double %expr_sitofp_tmp_l-r33, %unary_float-double_cast
  %assignment_trunc35 = fptrunc double %faddtmp34 to float
  %3 = call float @print_float(float %assignment_trunc35)
  %faddtmp16 = fadd float %faddtmp, %assignment_trunc
  %faddtmp28 = fadd float %assignment_trunc24, %faddtmp16
  %faddtmp39 = fadd float %assignment_trunc35, %faddtmp28
  ret float %faddtmp39
}
