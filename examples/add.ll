define i32 @add(i32 %a, i32 %b) {
entry:
  %s = add i32 %a, %b
  %t = mul i32 %s, %a
  ret i32 %t
}
