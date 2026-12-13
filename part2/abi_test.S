#include "rotate.h"

.intel_syntax noprefix
.text
#ifdef __APPLE__
#define ABI_TEST _abi_rotate
#define HOSTILE _hostile
#define ROTATE _rotate_asm
#else
#define ABI_TEST abi_rotate
#define HOSTILE hostile
#define ROTATE rotate_asm
.type ABI_TEST, @function
.type HOSTILE, @function
#endif

.globl ABI_TEST
ABI_TEST:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40
    mov QWORD PTR [rsp], rcx
    stmxcsr DWORD PTR [rsp + 8]
    fnstcw WORD PTR [rsp + 12]
    # Use nondefault rounding modes so a reset to default is detected.
    mov eax, DWORD PTR [rsp + 8]
    and eax, 0xffff9fff
    or eax, 0x2000
    mov DWORD PTR [rsp + 16], eax
    ldmxcsr DWORD PTR [rsp + 16]
    mov ax, WORD PTR [rsp + 12]
    and ax, 0xf3ff
    or ax, 0x0800
    mov WORD PTR [rsp + 20], ax
    fldcw WORD PTR [rsp + 20]

    mov rbx, rsp
    mov ebp, 0x1234
    mov r12d, 0x4567
    mov r13d, 0x89ab
    mov r14d, 0xcdef
    mov r15d, 0xfedc
    call ROTATE
    mov rcx, QWORD PTR [rsp]
    mov DWORD PTR [rcx], eax
    mov QWORD PTR [rcx + 8], rdx
    mov eax, 1
    cmp rbx, rsp
    jne .Lrestore
    cmp rbp, 0x1234
    jne .Lrestore
    cmp r12, 0x4567
    jne .Lrestore
    cmp r13, 0x89ab
    jne .Lrestore
    cmp r14, 0xcdef
    jne .Lrestore
    cmp r15, 0xfedc
    jne .Lrestore
    pushfq
    pop rcx
    test ecx, 0x400
    jnz .Lrestore
    stmxcsr DWORD PTR [rsp + 24]
    mov ecx, DWORD PTR [rsp + 24]
    xor ecx, DWORD PTR [rsp + 16]
    test ecx, 0xffc0
    jnz .Lrestore
    fnstcw WORD PTR [rsp + 24]
    mov cx, WORD PTR [rsp + 24]
    cmp cx, WORD PTR [rsp + 20]
    jne .Lrestore
    xor eax, eax
.Lrestore:
    cld
    ldmxcsr DWORD PTR [rsp + 8]
    fldcw WORD PTR [rsp + 12]
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret

#ifndef __APPLE__
.size ABI_TEST, . - ABI_TEST
#endif

.globl HOSTILE
HOSTILE:
    # Context fields: previous done, callback count, error.
    mov rax, rsp
    and eax, 15
    cmp eax, 8
    jne .Lerror
    pushfq
    pop rcx
    test ecx, 0x400
    jnz .Lerror
    mov rax, rdi
    sub rax, QWORD PTR [rsi]
    cmp rax, LAB_BLOCK
    jbe .Lrecord
.Lerror:
    mov QWORD PTR [rsi + 16], 1
.Lrecord:
    mov QWORD PTR [rsi], rdi
    inc QWORD PTR [rsi + 8]
    stmxcsr DWORD PTR [rsp - 4]
    xor BYTE PTR [rsp - 4], 1
    ldmxcsr DWORD PTR [rsp - 4]
    fnclex
    mov eax, 0xa5a5
    mov ecx, eax
    mov edx, eax
    mov esi, eax
    mov edi, eax
    mov r8d, eax
    mov r9d, eax
    mov r10d, eax
    mov r11d, eax
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    pcmpeqd xmm\n, xmm\n
    .endr
    ret

#ifndef __APPLE__
.size HOSTILE, . - HOSTILE
.section .note.GNU-stack,"",@progbits
#endif
