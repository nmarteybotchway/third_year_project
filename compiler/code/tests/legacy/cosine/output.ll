; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare float @print_float(float)

define float @cosine(float %x) {
entry:
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %n.0 = phi float [ 1.000000e+00, %entry ], [ %faddtmp19, %while.body ]
  %cos.0 = phi float [ 1.000000e+00, %entry ], [ %faddtmp15, %while.body ]
  %term.0 = phi float [ 1.000000e+00, %entry ], [ %divtmp10, %while.body ]
  %alt.0 = phi float [ -1.000000e+00, %entry ], [ %assignment_trunc, %while.body ]
  %ogttmp = fcmp ogt float %term.0, 0x3EB0C6F7A0000000
  br i1 %ogttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %fmultmp = fmul float %x, %term.0
  %fmultmp7 = fmul float %x, %fmultmp
  %divtmp = fdiv float %fmultmp7, %n.0
  %faddtmp = fadd float %n.0, 1.000000e+00
  %divtmp10 = fdiv float %divtmp, %faddtmp
  %fmultmp14 = fmul float %alt.0, %divtmp10
  %faddtmp15 = fadd float %cos.0, %fmultmp14
  %assignment_trunc = fneg float %alt.0
  %faddtmp19 = fadd float %n.0, 2.000000e+00
  br label %while.cond

while.end:                                        ; preds = %while.cond
  %0 = call float @print_float(float %cos.0)
  ret float %cos.0
}
