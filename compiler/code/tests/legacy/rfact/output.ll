; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

define i32 @multiplyNumbers(i32 %n) {
entry:
  %sgetmp = icmp sgt i32 %n, 0
  br i1 %sgetmp, label %if.then, label %if.end

if.then:                                          ; preds = %entry
  %subtmp = add nsw i32 %n, -1
  %0 = call i32 @multiplyNumbers(i32 %subtmp)
  %multmp = mul i32 %0, %n
  br label %if.end

if.end:                                           ; preds = %entry, %if.then
  %result.0 = phi i32 [ %multmp, %if.then ], [ 1, %entry ]
  ret i32 %result.0
}

define i32 @rfact(i32 %n) {
entry:
  %0 = call i32 @multiplyNumbers(i32 %n)
  ret i32 %0
}
