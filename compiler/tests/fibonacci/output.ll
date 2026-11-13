; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @fibonacci(i32 %n) {
entry:
  %0 = call i32 @print_int(i32 %n)
  br label %while.cond

while.cond:                                       ; preds = %while.body, %entry
  %second.0 = phi i32 [ 1, %entry ], [ %second.1, %while.body ]
  %first.0 = phi i32 [ 0, %entry ], [ %first.1, %while.body ]
  %c.0 = phi i32 [ 1, %entry ], [ %addtmp13, %while.body ]
  %total.0 = phi i32 [ 0, %entry ], [ %addtmp16, %while.body ]
  %slttmp = icmp slt i32 %c.0, %n
  br i1 %slttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %sletmp = icmp slt i32 %c.0, 2
  %addtmp = add i32 %first.0, %second.0
  %next.0 = select i1 %sletmp, i32 %c.0, i32 %addtmp
  %second.1 = select i1 %sletmp, i32 %second.0, i32 %addtmp
  %first.1 = select i1 %sletmp, i32 %first.0, i32 %second.0
  %1 = call i32 @print_int(i32 %next.0)
  %addtmp13 = add i32 %c.0, 1
  %addtmp16 = add i32 %next.0, %total.0
  br label %while.cond

while.end:                                        ; preds = %while.cond
  %2 = call i32 @print_int(i32 %total.0)
  ret i32 %total.0
}
