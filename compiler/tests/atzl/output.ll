; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @atzl(i32 %n) {
entry:
  %slttmp = icmp slt i32 %n, 10
  br i1 %slttmp, label %return, label %while.cond

while.cond:                                       ; preds = %entry, %if.else8
  %n1.0 = phi i32 [ %addtmp, %if.else8 ], [ %n, %entry ]
  %sremtmp = srem i32 %n1.0, 10
  %eqtmp = icmp eq i32 %sremtmp, 0
  br i1 %eqtmp, label %if.then6, label %if.else8

if.then6:                                         ; preds = %while.cond
  %divtmp = sdiv i32 %n1.0, 10
  %0 = call i32 @atzl(i32 %divtmp)
  br label %return

if.else8:                                         ; preds = %while.cond
  %addtmp = add i32 %n1.0, 1
  br label %while.cond

return:                                           ; preds = %entry, %if.then6
  %atzl.0 = phi i32 [ %0, %if.then6 ], [ %n, %entry ]
  ret i32 %atzl.0
}
