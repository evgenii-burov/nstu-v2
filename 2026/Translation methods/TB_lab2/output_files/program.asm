.386
.model flat, stdcall

includelib legacy_stdio_definitions.lib

extern printf: proc
ExitProcess PROTO :DWORD
.data
fmt_int db "%d", 10, 0
v_a dd 0
tmp0 dd 0

.code
main proc
	push offset v_a
	push 2
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push offset tmp0
	push dword ptr [v_a]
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
	push dword ptr [v_a]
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
	push offset v_a
	push dword ptr [v_a]
	push 3
	pop ebx
	pop eax
	add eax, ebx
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [v_a]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
L3:
	push offset v_a
	push dword ptr [v_a]
	push 9
	pop ebx
	pop eax
	imul eax, ebx
	push eax
	pop ebx
	pop eax
	mov dword ptr [eax], ebx
	push dword ptr [v_a]
	pop eax
	push eax
	push offset fmt_int
	call printf
	add esp, 8
L0:
	push 0
	call ExitProcess
main endp
end main
