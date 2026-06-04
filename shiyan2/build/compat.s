.intel_syntax noprefix
.global main
.data
format_str:
.asciz "%d\n"
.extern printf
.text
hello:
push ebp
mov ebp, esp
sub esp, 0
mov eax, 7
push eax
push offset format_str
call printf
add esp, 8
mov eax, 0
jmp .L_func_end_1
.L_func_end_1:
mov esp, ebp
pop ebp
ret
main:
push ebp
mov ebp, esp
sub esp, 0
call hello
mov eax, 0
jmp .L_func_end_2
.L_func_end_2:
mov esp, ebp
pop ebp
ret
