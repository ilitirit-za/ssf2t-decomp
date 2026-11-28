; Name:        tasks_win64.asm
; Description: the Windows x64 tasks' switch for MSVC (MASM): what runtime/src/tasks.cpp writes for GCC and Clang
; Version:     0.1.0
; Created:     16-11-2026
;
; license:BSD-3-Clause
; host_task_swap(void **save_sp, void *load_sp): the registers a callee keeps (RBX, RBP, RDI, RSI, R12-R15,
; XMM6-XMM15) and the TIB's stack bounds pushed on the running task's stack, its stack pointer kept, the other
; task's taken and the same popped from it. host_task_trampoline: where a new task's first switch returns to.

EXTERN host_task_entry:PROC

.CODE

host_task_swap PROC
	push rbp
	push rbx
	push rdi
	push rsi
	push r12
	push r13
	push r14
	push r15
	push qword ptr gs:[08h]          ; StackBase
	push qword ptr gs:[10h]          ; StackLimit
	push qword ptr gs:[1478h]        ; DeallocationStack
	sub rsp, 160
	movaps [rsp + 00h], xmm6
	movaps [rsp + 10h], xmm7
	movaps [rsp + 20h], xmm8
	movaps [rsp + 30h], xmm9
	movaps [rsp + 40h], xmm10
	movaps [rsp + 50h], xmm11
	movaps [rsp + 60h], xmm12
	movaps [rsp + 70h], xmm13
	movaps [rsp + 80h], xmm14
	movaps [rsp + 90h], xmm15
	mov [rcx], rsp
	mov rsp, rdx
	movaps xmm6, [rsp + 00h]
	movaps xmm7, [rsp + 10h]
	movaps xmm8, [rsp + 20h]
	movaps xmm9, [rsp + 30h]
	movaps xmm10, [rsp + 40h]
	movaps xmm11, [rsp + 50h]
	movaps xmm12, [rsp + 60h]
	movaps xmm13, [rsp + 70h]
	movaps xmm14, [rsp + 80h]
	movaps xmm15, [rsp + 90h]
	add rsp, 160
	pop qword ptr gs:[1478h]
	pop qword ptr gs:[10h]
	pop qword ptr gs:[08h]
	pop r15
	pop r14
	pop r13
	pop r12
	pop rsi
	pop rdi
	pop rbx
	pop rbp
	ret
host_task_swap ENDP

host_task_trampoline PROC
	and rsp, -16
	sub rsp, 32
	call host_task_entry
	ud2
host_task_trampoline ENDP

END
