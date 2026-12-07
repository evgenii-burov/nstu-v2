.386
.model flat, stdcall

includelib legacy_stdio_definitions.lib

extern printf: proc
ExitProcess PROTO :DWORD
.data
fmt_int db "%d", 10, 0
v_CONST_NUM dd 0
v_a dd 0
tmp0 dd 0
v_b dd 0

.code
main proc
LLIZ:
	push offset v_CONST_NUM
	push 22
	pop eax
	neg eax
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push offset v_a
	push 213
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [v_a]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
	push 789
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
	push dword ptr [v_CONST_NUM]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
	push offset tmp0
	push dword ptr [v_a]
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [tmp0]
	push 0
	pop ebx
	pop eax
	cmp eax, ebx
	sete al
	movzx eax, al
	push eax
	pop eax
	test eax, eax
	jz L1
	push offset v_a
	push 1
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	jmp L0
	jmp L2
L1:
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
	jz L3
L2:
	push offset v_b
	push dword ptr [v_a]
	push 2
	pop ebx
	pop eax
	cmp eax, ebx
	sete al
	movzx eax, al
	push eax
	push dword ptr [v_a]
	push 5
	pop ebx
	pop eax
	cmp eax, ebx
	setl al
	movzx eax, al
	push eax
	pop ebx
	pop eax
	cmp eax, ebx
	setne al
	movzx eax, al
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	jmp L0
	jmp L4
L3:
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
	jz L5
L4:
	push offset v_a
	push dword ptr [v_a]
	push 1
	pop ebx
	pop eax
	cmp eax, ebx
	setl al
	movzx eax, al
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	jmp L0
L5:
	jmp L0
L0:
	push 0
	call ExitProcess
main endp
end main
