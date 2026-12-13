.intel_syntax noprefix

#ifndef SEED
#define SEED 2463534242
#endif
#if SEED <= 0 || SEED > 0xffffffff
#error SEED must be a nonzero uint32_t
#endif

.section .data
.macro object name, size
    .globl \name
    .type \name, @object
    .size \name, \size
\name:
.endm
object input, 4
    .long 0xdeadbeef
object seed, 4
    .long SEED

.section .bss
.balign 8
object mismatches, 8
    .zero 8
object res_base, 1
    .zero 1
object res_mod, 1
    .zero 1
object ok, 1
    .zero 1

.section .text
.globl _start, done
.type _start, @function
_start:
    mov edi, DWORD PTR [rip + input]
    call compare
#ifdef SELFTEST
    lea r12, [rip + cases]
    lea r13, [rip + cases_end]
.Lcases:
    mov edi, DWORD PTR [r12]
    call compare
    add r12, 4
    cmp r12, r13
    jb .Lcases
    mov r12d, 1
    mov r13d, 32
.Lone_bit:
    mov edi, r12d
    call compare
    mov edi, r12d
    not edi
    call compare
    shl r12d, 1
    dec r13d
    jne .Lone_bit
    mov r12d, DWORD PTR [rip + seed]
    mov r13d, 1000000
.Lrandom:
    mov eax, r12d
    shl eax, 13
    xor r12d, eax
    mov eax, r12d
    shr eax, 17
    xor r12d, eax
    mov eax, r12d
    shl eax, 5
    xor r12d, eax
    mov edi, r12d
    call compare
    dec r13d
    jne .Lrandom
    cmp QWORD PTR [rip + mismatches], 0
    sete BYTE PTR [rip + ok]
#endif
#ifdef PRINT
    movzx eax, BYTE PTR [rip + res_mod]
    sub rsp, 16
    lea rsi, [rsp + 15]
    mov BYTE PTR [rsi], 10
    mov ecx, 10
.Ldigit:
    xor edx, edx
    div ecx
    add dl, '0'
    dec rsi
    mov BYTE PTR [rsi], dl
    test eax, eax
    jne .Ldigit
    lea rdx, [rsp + 16]
    sub rdx, rsi
    mov eax, 1
    mov edi, 1
    syscall
#endif
    movzx edi, BYTE PTR [rip + ok]
    xor edi, 1
    mov eax, 60
done:
    syscall
.size _start, . - _start

.type compare, @function
compare:
    push rdi
    call solve_base
    mov BYTE PTR [rip + res_base], al
    mov edi, DWORD PTR [rsp]
    call solve_mod
    pop rdi
    mov BYTE PTR [rip + res_mod], al
    cmp al, BYTE PTR [rip + res_base]
    sete BYTE PTR [rip + ok]
    je .Lequal
    inc QWORD PTR [rip + mismatches]
.Lequal:
    ret
.size compare, . - compare

.globl solve_base
.type solve_base, @function
solve_base:
    xor eax, eax
    mov ecx, 32
.Lbit:
    shr edi, 1
    adc eax, 0
    dec ecx
    jne .Lbit
    ret
.size solve_base, . - solve_base

.globl solve_mod
.type solve_mod, @function
solve_mod:
    mov eax, edi
    mov rdx, rax
    shr rdx, 1
    and rdx, 0x55555555
    sub rax, rdx
    mov rdx, rax
    shr rdx, 2
    and rdx, 0x33333333
    and rax, 0x33333333
    add rax, rdx
    mov rdx, rax
    shr rdx, 4
    add rax, rdx
    and rax, 0x0f0f0f0f
    imul rax, rax, 0x01010101
    shr rax, 24
    and eax, 0xff
    ret
.size solve_mod, . - solve_mod

#ifdef SELFTEST
.section .rodata
cases:
    .long 0, 0xffffffff, 0x55555555, 0xaaaaaaaa, 0xdeadbeef, 0x7fffffff
cases_end:
#endif
.section .note.GNU-stack,"",@progbits
