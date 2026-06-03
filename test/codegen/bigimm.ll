; A constant wider than 16 bits is materialized with lui + ori.
; CHECK-LABEL: big:
; CHECK: lui r{{[0-9]+}}, 1
; CHECK: ori
define i32 @big(i32 %x) {
  %r = add i32 %x, 100000
  ret i32 %r
}
