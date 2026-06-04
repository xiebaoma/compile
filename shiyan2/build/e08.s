.intel_syntax noprefix
.global main
.data
format_str:
.asciz "%d\n"
.extern printf
.text
factorial:
push ebp
mov ebp, esp
sub esp, 0
mov eax, DWORD PTR [ebp+8]
push eax
mov eax, 1
pop ecx
cmp ecx, eax
setle al
movzx eax, al
cmp eax, 0
je .L_if_else_2
mov eax, 1
jmp .L_func_end_1
jmp .L_if_end_3
.L_if_else_2:
mov eax, DWORD PTR [ebp+8]
push eax
mov eax, DWORD PTR [ebp+8]
push eax
mov eax, 1
pop ecx
sub ecx, eax
mov eax, ecx
push eax
call factorial
add esp, 4
pop ecx
imul eax, ecx
jmp .L_func_end_1
.L_if_end_3:
.L_func_end_1:
mov esp, ebp
pop ebp
ret
main:
push ebp
mov ebp, esp
sub esp, 16
mov eax, 3
mov DWORD PTR [ebp-4], eax
.L_while_cond_5:
mov eax, DWORD PTR [ebp-4]
push eax
mov eax, 15
pop ecx
cmp ecx, eax
setle al
movzx eax, al
cmp eax, 0
je .L_while_end_6
mov eax, DWORD PTR [ebp-4]
push eax
mov eax, 2
pop ecx
push eax
mov eax, ecx
cdq
pop ecx
idiv ecx
mov eax, edx
push eax
mov eax, 0
pop ecx
cmp ecx, eax
sete al
movzx eax, al
cmp eax, 0
je .L_if_else_7
mov eax, DWORD PTR [ebp-4]
push eax
call factorial
add esp, 4
push eax
push offset format_str
call printf
add esp, 8
mov eax, 0
.L_if_else_7:
mov eax, DWORD PTR [ebp-4]
push eax
mov eax, 1
pop ecx
add eax, ecx
mov DWORD PTR [ebp-4], eax
jmp .L_while_cond_5
.L_while_end_6:
mov eax, 0
jmp .L_func_end_4
.L_func_end_4:
mov esp, ebp
pop ebp
ret
