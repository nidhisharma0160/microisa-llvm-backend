; CHECK-LABEL: add:
; CHECK: add r{{[0-9]+}}, r4, r5
; CHECK: mul
; CHECK: ret
define i32 @add(i32 %a, i32 %b) {
  %s = add i32 %a, %b
  %t = mul i32 %s, %a
  ret i32 %t
}
