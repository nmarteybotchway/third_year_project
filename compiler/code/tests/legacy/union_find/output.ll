; ModuleID = 'mini-c'
source_filename = "mini-c"
target triple = "x86_64-unknown-linux-gnu"

@MAX_SETS = common global i32 0, align 4
@numSets = common global i32 0, align 4

declare i32 @print_int(i32)

define i32 @find(i32 %i, ptr %parent) {
entry:
  %idxprom = sext i32 %i to i64
  %parent.addr.idx = getelementptr i32, ptr %parent, i64 %idxprom
  %0 = load i32, ptr %parent.addr.idx, align 4
  %eqtmp = icmp eq i32 %i, %0
  br i1 %eqtmp, label %return, label %if.else

if.else:                                          ; preds = %entry
  %1 = call i32 @find(i32 %0, ptr %parent)
  store i32 %1, ptr %parent.addr.idx, align 4
  br label %return

return:                                           ; preds = %entry, %if.else
  %find.0 = phi i32 [ %1, %if.else ], [ %i, %entry ]
  ret i32 %find.0
}

define void @unite(i32 %i, i32 %j, ptr %parent) {
entry:
  %0 = call i32 @find(i32 %i, ptr %parent)
  %1 = call i32 @find(i32 %j, ptr %parent)
  %netmp.not = icmp eq i32 %0, %1
  br i1 %netmp.not, label %if.end20, label %if.then

if.then:                                          ; preds = %entry
  %slttmp = icmp slt i32 %0, %1
  br i1 %slttmp, label %if.then12, label %if.else

if.then12:                                        ; preds = %if.then
  %idxprom = sext i32 %0 to i64
  %parent.addr.idx = getelementptr i32, ptr %parent, i64 %idxprom
  store i32 %1, ptr %parent.addr.idx, align 4
  br label %if.end

if.else:                                          ; preds = %if.then
  %idxprom16 = sext i32 %1 to i64
  %parent.addr.idx18 = getelementptr i32, ptr %parent, i64 %idxprom16
  store i32 %0, ptr %parent.addr.idx18, align 4
  br label %if.end

if.end:                                           ; preds = %if.else, %if.then12
  %numSets = load i32, ptr @numSets, align 4
  %subtmp = add i32 %numSets, -1
  store i32 %subtmp, ptr @numSets, align 4
  br label %if.end20

if.end20:                                         ; preds = %if.end, %entry
  ret void
}

define i32 @union_find(i32 %i, i32 %n, i32 %m, ptr %connections) {
entry:
  %parent = alloca [101 x i32], align 4
  %0 = call i32 @print_int(i32 -57)
  store i32 100, ptr @MAX_SETS, align 4
  %1 = call i32 @print_int(i32 %i)
  %MAX_SETS = load i32, ptr @MAX_SETS, align 4
  %sgttmp = icmp sgt i32 %n, %MAX_SETS
  br i1 %sgttmp, label %return, label %if.end

if.end:                                           ; preds = %entry
  store i32 %n, ptr @numSets, align 4
  br label %while.cond

while.cond:                                       ; preds = %while.body, %if.end
  %idx.0 = phi i32 [ 1, %if.end ], [ %addtmp, %while.body ]
  %slttmp = icmp slt i32 %idx.0, %m
  br i1 %slttmp, label %while.body, label %while.end

while.body:                                       ; preds = %while.cond
  %idxprom = sext i32 %idx.0 to i64
  %connections.addr.idx = getelementptr i32, ptr %connections, i64 %idxprom
  %arrayloadtmp = load i32, ptr %connections.addr.idx, align 4
  call void @unite(i32 %idx.0, i32 %arrayloadtmp, ptr nonnull %parent)
  %addtmp = add i32 %idx.0, 1
  br label %while.cond

while.end:                                        ; preds = %while.cond
  %numSets = load i32, ptr @numSets, align 4
  %2 = call i32 @print_int(i32 %numSets)
  %3 = call i32 @find(i32 %i, ptr nonnull %parent)
  br label %return

return:                                           ; preds = %entry, %while.end
  %union_find.0 = phi i32 [ %3, %while.end ], [ -1, %entry ]
  ret i32 %union_find.0
}
