; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

define i32 @factorial(i32 %n) {
entry:
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %i.0 = phi i32 [ 1, %entry ], [ %addtmp, %while.body ]
  %factorial2.0 = phi i32 [ 1, %entry ], [ %multmp, %while.body ]
  %sletmp.not = icmp sgt i32 %i.0, %n
  br i1 %sletmp.not, label %while.end, label %while.body

while.body:                                       ; preds = %while.cond
  %multmp = mul i32 %factorial2.0, %i.0
  %addtmp = add i32 %i.0, 1
  br label %while.cond

while.end:                                        ; preds = %while.cond
  ret i32 %factorial2.0
}
