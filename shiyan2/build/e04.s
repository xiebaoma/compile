.intel_syntax noprefix
.global main
.data
format_str:
.asciz "%d\n"
.extern printf
.text
main:
push ebp
mov ebp, esp
sub esp, 16
mov eax, 6421
mov DWORD PTR [ebp-4], eax
mov eax, 20
mov DWORD PTR [ebp-8], eax
mov eax, DWORD PTR [ebp-4]
push eax
mov eax, DWORD PTR [ebp-8]
pop ecx
push eax
mov eax, ecx
cdq
pop ecx
idiv ecx
mov eax, edx
push eax
mov eax, 1
pop ecx
cmp ecx, eax
sete al
movzx eax, al
cmp eax, 0
je .L_if_else_2
mov eax, DWORD PTR [ebp-4]
push eax
push offset format_str
call printf
add esp, 8
mov eax, 0
jmp .L_if_end_3
.L_if_else_2:
mov eax, DWORD PTR [ebp-8]
push eax
push offset format_str
call printf
add esp, 8
mov eax, 0
.L_if_end_3:
mov eax, 0
jmp .L_func_end_1
.L_func_end_1:
mov esp, ebp
pop ebp
ret
