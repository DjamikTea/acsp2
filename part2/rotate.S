#include "rotate.h"

.intel_syntax noprefix
.text
#ifdef __APPLE__
#define ROTATE _rotate_asm
#else
#define ROTATE rotate_asm
.type ROTATE, @function
#endif
.globl ROTATE
ROTATE:
    test rdi, rdi
    jz .Lbadarg
    cmp DWORD PTR [rdi + JOB_TAG], LAB_TAG
    jne .Lbadarg
    mov rax, QWORD PTR [rdi + JOB_ROWS]
    cmp rax, QWORD PTR [rdi + JOB_COLS]
    jne .Lbadarg
    # n*n*sizeof(int32_t) fits in size_t exactly when n <= INT32_MAX.
    cmp rax, 0x7fffffff
    ja .Loverflow
    mov rcx, QWORD PTR [rdi + JOB_DATA]
    test rax, rax
    jz .Lsave
    test rcx, rcx
    jz .Lbadarg

.Lsave:
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 16                # layer at [rsp], position at [rsp + 8]
    mov r12, rax               # n
    mov r13, rcx               # data
    mov r14, rsi               # callback
    mov r15, rdx               # context
    xor ebx, ebx               # moved
    xor ecx, ecx               # layer
    cmp r12, 2
    jb .Lfinish

.Llayer:
    mov QWORD PTR [rsp], rcx
    mov rdx, rcx               # col starts at layer
.Lcycle:
    mov QWORD PTR [rsp + 8], rdx
    mov r8, r12
    dec r8
    sub r8, rcx                # last = n - 1 - layer
    mov r9, r12
    dec r9
    sub r9, rdx                # mirror = n - 1 - col

    mov rax, rcx
    imul rax, r12
    add rax, rdx               # top = layer*n + col
    mov rsi, rdx
    imul rsi, r12
    add rsi, r8                # right = col*n + last
    mov rdi, r8
    imul rdi, r12
    add rdi, r9                # bottom = last*n + mirror
    imul r9, r12
    add r9, rcx                # left = mirror*n + layer

    mov r10d, DWORD PTR [r13 + rax*4]
    mov r11d, DWORD PTR [r13 + r9*4]
    mov DWORD PTR [r13 + rax*4], r11d
    mov r11d, DWORD PTR [r13 + rdi*4]
    mov DWORD PTR [r13 + r9*4], r11d
    mov r11d, DWORD PTR [r13 + rsi*4]
    mov DWORD PTR [r13 + rdi*4], r11d
    mov DWORD PTR [r13 + rsi*4], r10d
    add rbx, 4
    test ebx, LAB_BLOCK - 1
    jnz .Ladvance
    test r14, r14
    jz .Ladvance
    mov rdi, rbx
    mov rsi, r15
    call r14

.Ladvance:
    mov rcx, QWORD PTR [rsp]
    mov rdx, QWORD PTR [rsp + 8]
    inc rdx
    mov rax, r12
    dec rax
    sub rax, rcx
    cmp rdx, rax
    jb .Lcycle
    inc rcx
    mov rax, r12
    shr rax, 1
    cmp rcx, rax
    jb .Llayer

.Lfinish:
    test r14, r14
    jz .Lreturn
    test rbx, rbx
    jz .Lnotify
    test ebx, LAB_BLOCK - 1
    jz .Lreturn
.Lnotify:
    mov rdi, rbx
    mov rsi, r15
    call r14
.Lreturn:
    xor eax, eax
    mov rdx, rbx
    add rsp, 16
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
.Lbadarg:
    mov eax, LAB_EBADARG
    xor edx, edx
    ret
.Loverflow:
    mov eax, LAB_EOVERFLOW
    xor edx, edx
    ret
#ifndef __APPLE__
.size ROTATE, . - ROTATE
.section .note.GNU-stack,"",@progbits
#endif
