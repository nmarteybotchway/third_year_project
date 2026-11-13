; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

@a = common global [10 x i32] zeroinitializer, align 8
@b = common global [10 x [10 x i32]] zeroinitializer, align 8

declare i32 @print_int(i32)

define i32 @init_arrays() {
entry:
  br label %while.cond

while.cond:                                       ; preds = %while.end, %entry
  %i.0 = phi i32 [ 0, %entry ], [ %addtmp18, %while.end ]
  %slttmp = icmp slt i32 %i.0, 10
  br i1 %slttmp, label %while.cond2, label %while.end21

while.cond2:                                      ; preds = %while.cond, %while.body6
  %j.0 = phi i32 [ %addtmp12, %while.body6 ], [ 0, %while.cond ]
  %slttmp4 = icmp slt i32 %j.0, 10
  br i1 %slttmp4, label %while.body6, label %while.end

while.body6:                                      ; preds = %while.cond2
  %idxprom = sext i32 %i.0 to i64
  %idxprom9 = sext i32 %j.0 to i64
  %b_offset = getelementptr [10 x i32], ptr @b, i64 %idxprom, i64 %idxprom9
  %addtmp = add i32 %i.0, 1
  %addtmp12 = add i32 %j.0, 1
  %multmp = mul i32 %addtmp12, %addtmp
  store i32 %multmp, ptr %b_offset, align 4
  br label %while.cond2

while.end:                                        ; preds = %while.cond2
  %idxprom16 = sext i32 %i.0 to i64
  %a_offset = getelementptr i32, ptr @a, i64 %idxprom16
  %addtmp18 = add i32 %i.0, 1
  store i32 %addtmp18, ptr %a_offset, align 4
  br label %while.cond

while.end21:                                      ; preds = %while.cond
  ret i32 0
}

define i32 @vector_weighted_total() {
entry:
  %0 = call i32 @init_arrays()
  br label %while.cond

while.cond:                                       ; preds = %while.end, %entry
  %i.0 = phi i32 [ 0, %entry ], [ %addtmp16, %while.end ]
  %total.0 = phi i32 [ 0, %entry ], [ %total.1, %while.end ]
  %slttmp = icmp slt i32 %i.0, 10
  br i1 %slttmp, label %while.cond2, label %while.end17

while.cond2:                                      ; preds = %while.cond, %while.body6
  %total.1 = phi i32 [ %addtmp, %while.body6 ], [ %total.0, %while.cond ]
  %j.0 = phi i32 [ %addtmp14, %while.body6 ], [ 0, %while.cond ]
  %slttmp4 = icmp slt i32 %j.0, 10
  br i1 %slttmp4, label %while.body6, label %while.end

while.body6:                                      ; preds = %while.cond2
  %idxprom = sext i32 %i.0 to i64
  %a_offset = getelementptr i32, ptr @a, i64 %idxprom
  %idxprom12 = sext i32 %j.0 to i64
  %b_offset = getelementptr [10 x i32], ptr @b, i64 %idxprom, i64 %idxprom12
  %1 = load i32, ptr %a_offset, align 4
  %2 = load i32, ptr %b_offset, align 4
  %multmp = mul i32 %2, %1
  %addtmp = add i32 %multmp, %total.1
  %addtmp14 = add i32 %j.0, 1
  br label %while.cond2

while.end:                                        ; preds = %while.cond2
  %addtmp16 = add i32 %i.0, 1
  br label %while.cond

while.end17:                                      ; preds = %while.cond
  ret i32 %total.0
}
