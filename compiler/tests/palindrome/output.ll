; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

define i32 @palindrome(i32 %number) {
entry:
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %rev.0 = phi i32 [ 0, %entry ], [ %addtmp, %while.body ]
  %number1.0 = phi i32 [ %number, %entry ], [ %divtmp, %while.body ]
  %sgttmp = icmp sgt i32 %number1.0, 0
  br i1 %sgttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %sremtmp = urem i32 %number1.0, 10
  %multmp = mul i32 %rev.0, 10
  %addtmp = add i32 %sremtmp, %multmp
  %divtmp = udiv i32 %number1.0, 10
  br label %while.cond

while.end:                                        ; preds = %while.cond
  %eqtmp = icmp eq i32 %number, %rev.0
  %. = select i1 %eqtmp, i32 1, i32 0
  ret i32 %.
}
