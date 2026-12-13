.intel_syntax noprefix
.data
.type value, @object
value: .long 7
.size value, . - value

.text
.globl probe_load, probe_call
.type probe_load, @function
.type probe_call, @function
#ifdef HIDDEN
.hidden probe_load
#endif
probe_load:
#ifdef ABSOLUTE
    mov eax, DWORD PTR [value]
#else
    mov eax, DWORD PTR [rip + value]
#endif
    ret
.size probe_load, . - probe_load
probe_call:
#ifdef HIDDEN
    jmp probe_load
#else
    jmp probe_load@PLT
#endif
.size probe_call, . - probe_call
.section .note.GNU-stack,"",@progbits
