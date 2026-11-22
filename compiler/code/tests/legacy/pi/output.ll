; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

define float @pi() {
entry:
  %flag = alloca i32, align 4
  store i32 1, ptr %flag, align 4
  br label %while.cond

while.cond:                                       ; preds = %if.end, %entry
  %PI.0 = phi float [ 3.000000e+00, %entry ], [ %PI.1, %if.end ]
  %i.0 = phi i32 [ 2, %entry ], [ %addtmp23.pre-phi, %if.end ]
  %slttmp = icmp slt i32 %i.0, 100
  br i1 %slttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %flag2 = load i32, ptr %flag, align 4
  %if_cond_null_check_tmp.not = icmp eq i32 %flag2, 0
  br i1 %if_cond_null_check_tmp.not, label %if.else, label %if.then

if.then:                                          ; preds = %while.body
  %addtmp = add nuw nsw i32 %i.0, 1
  %multmp = mul i32 %addtmp, %i.0
  %addtmp7 = add i32 %i.0, 2
  %multmp8 = mul i32 %multmp, %addtmp7
  %expr_sitofp_tmp_r-l = sitofp i32 %multmp8 to double
  %divtmp = fdiv double 4.000000e+00, %expr_sitofp_tmp_r-l
  %expr_float_to_double_cast = fpext float %PI.0 to double
  %faddtmp = fadd double %expr_float_to_double_cast, %divtmp
  br label %if.end

if.else:                                          ; preds = %while.body
  %addtmp12 = add nuw nsw i32 %i.0, 1
  %multmp13 = mul i32 %addtmp12, %i.0
  %addtmp15 = add i32 %i.0, 2
  %multmp16 = mul i32 %multmp13, %addtmp15
  %expr_sitofp_tmp_r-l17 = sitofp i32 %multmp16 to double
  %divtmp18 = fdiv double 4.000000e+00, %expr_sitofp_tmp_r-l17
  %expr_float_to_double_cast19 = fpext float %PI.0 to double
  %fsubtmp = fsub double %expr_float_to_double_cast19, %divtmp18
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then
  %addtmp23.pre-phi = phi i32 [ %addtmp15, %if.else ], [ %addtmp7, %if.then ]
  %PI.1.in = phi double [ %faddtmp, %if.then ], [ %fsubtmp, %if.else ]
  %PI.1 = fptrunc double %PI.1.in to float
  store i1 %if_cond_null_check_tmp.not, ptr %flag, align 1
  br label %while.cond

while.end:                                        ; preds = %while.cond
  ret float %PI.0
}
