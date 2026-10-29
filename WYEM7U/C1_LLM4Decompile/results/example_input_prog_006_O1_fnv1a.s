<fnv1a>:
endbr64
movzbl (%rdi),%edx
mov    $0x811c9dc5,%eax
test   %dl,%dl
je     1392 <fnv1a+0x27>
add    $0x1,%rdi
movzbl %dl,%edx
xor    %rdx,%rax
imul   $0x1000193,%eax,%eax
movzbl (%rdi),%edx
test   %dl,%dl
jne    137b <fnv1a+0x10>
ret