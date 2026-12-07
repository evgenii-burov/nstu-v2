.386
.model flat, stdcall

includelib legacy_stdio_definitions.lib

extern printf: proc
ExitProcess PROTO :DWORD
.data
fmt_int db "%d", 10, 0
v_int_case dd 0
v_int_case1 dd 0
tmp0 dd 0
tmp1 dd 0

.code
main proc
LLIZ:
	push offset v_int_case
	push 2
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push offset v_int_case1
	push 2
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push offset tmp0
	push dword ptr [v_int_case]
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [tmp0]
	push 1
	pop ebx
	pop eax
	cmp eax, ebx
	sete al
	movzx eax, al
	push eax
	pop eax
	test eax, eax
	jz L1
	push offset v_int_case
	push dword ptr [v_int_case]
	push 10
	pop ebx
	pop eax
	add eax, ebx
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [v_int_case]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
	jmp L0
	jmp L2
L1:
	push dword ptr [tmp0]
	push 2
	pop ebx
	pop eax
	cmp eax, ebx
	sete al
	movzx eax, al
	push eax
	pop eax
	test eax, eax
	jz L3
L2:
	push offset tmp1
	push dword ptr [v_int_case1]
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [tmp1]
	push 1
	pop ebx
	pop eax
	cmp eax, ebx
	sete al
	movzx eax, al
	push eax
	pop eax
	test eax, eax
	jz L5
	push offset v_int_case1
	push dword ptr [v_int_case1]
	push 10
	pop ebx
	pop eax
	add eax, ebx
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [v_int_case1]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
	jmp L4
	jmp L6
L5:
	push dword ptr [tmp1]
	push 2
	pop ebx
	pop eax
	cmp eax, ebx
	sete al
	movzx eax, al
	push eax
	pop eax
	test eax, eax
	jz L7
L6:
	push offset v_int_case1
	push dword ptr [v_int_case1]
	push 20
	pop ebx
	pop eax
	add eax, ebx
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [v_int_case1]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
	jmp L4
L7:
L4:
	jmp L0
L3:
L0:
	push 0
	call ExitProcess
main endp
end main
