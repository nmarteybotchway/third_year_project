; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

declare i32 @print_int(i32)

define i32 @is_leap(i32 %year) {
entry:
  %0 = and i32 %year, 3
  %eqtmp = icmp eq i32 %0, 0
  br i1 %eqtmp, label %if.then, label %if.end16

if.then:                                          ; preds = %entry
  %sremtmp4 = srem i32 %year, 100
  %eqtmp5 = icmp eq i32 %sremtmp4, 0
  br i1 %eqtmp5, label %if.then7, label %if.end16

if.then7:                                         ; preds = %if.then
  %sremtmp9 = srem i32 %year, 400
  %eqtmp10 = icmp eq i32 %sremtmp9, 0
  %. = select i1 %eqtmp10, i32 1, i32 0
  br label %if.end16

if.end16:                                         ; preds = %entry, %if.then7, %if.then
  %isLeap.2 = phi i32 [ %., %if.then7 ], [ 1, %if.then ], [ 0, %entry ]
  ret i32 %isLeap.2
}
