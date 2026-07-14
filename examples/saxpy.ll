; Integer SAXPY: y[i] = a*x[i] + y[i] over n elements.
define void @saxpy(i32 %a, i32* %x, i32* %y, i32 %n) {
entry:
  br label %loop

loop:
  %i = phi i32 [ 0, %entry ], [ %i.next, %loop ]
  %px = getelementptr i32, i32* %x, i32 %i
  %xi = load i32, i32* %px
  %py = getelementptr i32, i32* %y, i32 %i
  %yi = load i32, i32* %py
  %ax = mul i32 %a, %xi
  %r = add i32 %ax, %yi
  store i32 %r, i32* %py
  %i.next = add i32 %i, 1
  %c = icmp slt i32 %i.next, %n
  br i1 %c, label %loop, label %exit

exit:
  ret void
}
