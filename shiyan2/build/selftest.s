.intel_syntax noprefix
.global main
.data
format_str:
.asciz "%d\n"
.extern printf
.text
add:
push ebp
mov ebp, esp
sub esp, 0
mov eax, DWORD PTR [ebp+12]
push eax
mov eax, 10
pop ebx
imul eax, ebx
push eax
mov eax, DWORD PTR [ebp+8]
pop ebx
add eax, ebx
jmp .L_func_end_1
.L_func_end_1:
mov esp, ebp
pop ebp
ret
mix:
push ebp
mov ebp, esp
sub esp, 0
mov eax, DWORD PTR [ebp+16]
push eax
mov eax, DWORD PTR [ebp+12]
push eax
call add
add esp, 8
push eax
mov eax, DWORD PTR [ebp+8]
pop ebx
add eax, ebx
jmp .L_func_end_2
.L_func_end_2:
mov esp, ebp
pop ebp
ret
main:
push ebp
mov ebp, esp
sub esp, 0
mov eax, 3
push eax
mov eax, 7
push eax
call add
add esp, 8
push eax
push offset format_str
call printf
add esp, 8
mov eax, 0
mov eax, 1
push eax
mov eax, 2
push eax
mov eax, 30
push eax
call mix
add esp, 12
push eax
push offset format_str
call printf
add esp, 8
mov eax, 0
mov eax, 0
jmp .L_func_end_3
.L_func_end_3:
mov esp, ebp
pop ebp
ret
