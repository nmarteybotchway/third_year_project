; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @vector_total(ptr %a, ptr %b, i32 %n) {
entry:
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %i.0 = phi i32 [ 0, %entry ], [ %addtmp10, %while.body ]
  %total.0 = phi i32 [ 0, %entry ], [ %addtmp8, %while.body ]
  %slttmp = icmp slt i32 %i.0, %n
  br i1 %slttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %idxprom = sext i32 %i.0 to i64
  %a.addr.idx = getelementptr i32, ptr %a, i64 %idxprom
  %0 = load i32, ptr %a.addr.idx, align 4
  %addtmp = add i32 %0, %total.0
  %b.addr.idx = getelementptr i32, ptr %b, i64 %idxprom
  %1 = load i32, ptr %b.addr.idx, align 4
  %addtmp8 = add i32 %addtmp, %1
  %addtmp10 = add i32 %i.0, 1
  br label %while.cond

while.end:                                        ; preds = %while.cond
  ret i32 %total.0
}
