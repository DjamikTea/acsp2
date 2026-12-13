.intel_syntax noprefix
.text

.macro function name
#ifdef __APPLE__
    .globl _\name
_\name:
#else
    .globl \name
    .type \name, @function
\name:
#endif
.endm

.macro endfunction name
#ifndef __APPLE__
    .size \name, . - \name
#endif
.endm

function matrix_trace
    xor eax, eax
    test rsi, rsi
    jz .Ltrace_done
    lea r9, [rsi*4 + 4]
.Ltrace:
    movsxd r8, DWORD PTR [rdi]
    add rax, r8
    add rdi, r9
    dec rsi
    jnz .Ltrace
.Ltrace_done:
    ret
endfunction matrix_trace

function matrix_sum
    xor eax, eax
    test rsi, rsi
    jz .Lsum_done
.Lsum:
    movsxd r8, DWORD PTR [rdi]
    add rax, r8
    add rdi, 4
    dec rsi
    jnz .Lsum
.Lsum_done:
    ret
endfunction matrix_sum

function matrix_max
    mov eax, 0x80000000
    test rsi, rsi
    jz .Lmax_done
.Lmax:
    cmp eax, DWORD PTR [rdi]
    cmovl eax, DWORD PTR [rdi]
    add rdi, 4
    dec rsi
    jnz .Lmax
.Lmax_done:
    ret
endfunction matrix_max

#ifndef __APPLE__
.section .note.GNU-stack,"",@progbits
#endif
