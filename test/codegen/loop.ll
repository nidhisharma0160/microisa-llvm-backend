; CHECK-LABEL: sum:
; CHECK: lw r{{[0-9]+}}, 0(r{{[0-9]+}})
; CHECK: blt r{{[0-9]+}}, r{{[0-9]+}}, .LBB_sum_
; CHECK: ret
define i32 @sum(i32* %a, i32 %n) {
entry:
  br label %loop

loop:
  %i = phi i32 [ 0, %entry ], [ %i.next, %loop ]
  %acc = phi i32 [ 0, %entry ], [ %acc.next, %loop ]
  %p = getelementptr i32, i32* %a, i32 %i
  %v = load i32, i32* %p
  %acc.next = add i32 %acc, %v
  %i.next = add i32 %i, 1
  %cond = icmp slt i32 %i.next, %n
  br i1 %cond, label %loop, label %exit

exit:
  ret i32 %acc
}
