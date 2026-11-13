; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare float @print_float(float)

define i32 @matrix_mul(ptr %a, ptr %b, ptr %c, i32 %n) {
entry:
  br label %while.cond

while.cond:                                       ; preds = %while.end36, %entry
  %i.0 = phi i32 [ 0, %entry ], [ %addtmp38, %while.end36 ]
  %slttmp = icmp slt i32 %i.0, %n
  br i1 %slttmp, label %while.cond4, label %while.end39

while.cond4:                                      ; preds = %while.cond, %while.end
  %j.0 = phi i32 [ %addtmp35, %while.end ], [ 0, %while.cond ]
  %slttmp7 = icmp slt i32 %j.0, %n
  br i1 %slttmp7, label %while.cond10, label %while.end36

while.cond10:                                     ; preds = %while.cond4, %while.body15
  %k.0 = phi i32 [ %addtmp, %while.body15 ], [ 0, %while.cond4 ]
  %slttmp13 = icmp slt i32 %k.0, %n
  br i1 %slttmp13, label %while.body15, label %while.end

while.body15:                                     ; preds = %while.cond10
  %idxprom = sext i32 %i.0 to i64
  %idxprom18 = sext i32 %j.0 to i64
  %c.addr.idx = getelementptr [10 x float], ptr %c, i64 %idxprom, i64 %idxprom18
  %idxprom28 = sext i32 %k.0 to i64
  %a.addr.idx = getelementptr [10 x float], ptr %a, i64 %idxprom, i64 %idxprom28
  %b.addr.idx = getelementptr [10 x float], ptr %b, i64 %idxprom28, i64 %idxprom18
  %0 = load float, ptr %a.addr.idx, align 4
  %1 = load float, ptr %b.addr.idx, align 4
  %fmultmp = fmul float %0, %1
  %2 = load float, ptr %c.addr.idx, align 4
  %faddtmp = fadd float %2, %fmultmp
  store float %faddtmp, ptr %c.addr.idx, align 4
  %addtmp = add i32 %k.0, 1
  br label %while.cond10

while.end:                                        ; preds = %while.cond10
  %addtmp35 = add i32 %j.0, 1
  br label %while.cond4

while.end36:                                      ; preds = %while.cond4
  %addtmp38 = add i32 %i.0, 1
  br label %while.cond

while.end39:                                      ; preds = %while.cond
  ret i32 0
}
