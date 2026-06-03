; A call saves the return address and passes its argument in r4.
; CHECK-LABEL: caller:
; CHECK: sw lr,
; CHECK: call callee
; CHECK: ret
declare i32 @callee(i32)

define i32 @caller(i32 %x) {
  %r = call i32 @callee(i32 %x)
  ret i32 %r
}
