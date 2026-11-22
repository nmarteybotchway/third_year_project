; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @collatz(i32 %x) {
entry:
  %sletmp = icmp slt i32 %x, 1
  br i1 %sletmp, label %return, label %while.cond

while.cond:                                       ; preds = %entry, %if.end7
  %answer.0 = phi i32 [ %addtmp16, %if.end7 ], [ 0, %entry ]
  %x1.0 = phi i32 [ %x1.1, %if.end7 ], [ %x, %entry ]
  %eqtmp = icmp eq i32 %x1.0, 1
  br i1 %eqtmp, label %return, label %if.end7

if.end7:                                          ; preds = %while.cond
  %0 = and i32 %x1.0, 1
  %eqtmp9 = icmp eq i32 %0, 0
  %divtmp = ashr exact i32 %x1.0, 1
  %multmp = mul i32 %x1.0, 3
  %addtmp = add i32 %multmp, 1
  %x1.1 = select i1 %eqtmp9, i32 %divtmp, i32 %addtmp
  %addtmp16 = add i32 %answer.0, 1
  br label %while.cond

return:                                           ; preds = %while.cond, %entry
  %collatz.0 = phi i32 [ -1, %entry ], [ %answer.0, %while.cond ]
  ret i32 %collatz.0
}
