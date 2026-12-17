        .intel_syntax noprefix
        .text
        .globl add_clamped
        .type add_clamped, @function
add_clamped:
    //пролог
    push    rbp
    mov     rbp, rsp //rbp - текущий в стеке

    // rdi - dst, rsi - src, rdx - n
    xor     r9, r9 //сколько сумм ограничили
    xor     rcx, rcx //i

cycle:
    cmp     rcx, rdx
    jae     end

    movsx   eax, WORD PTR [rdi + 2*rcx] //расширяем до 32 бит, чтобы сумма влезла
    movsx   r8d, WORD PTR [rsi + 2*rcx]
    add     eax, r8d

    cmp     eax, 32767
    jg      too_big
    cmp     eax, -32768
    jl      too_small
    jmp     write

too_big:
    mov     eax, 32767
    inc     r9
    jmp     write

too_small:
    mov     eax, -32768
    inc     r9

write:
    mov     WORD PTR [rdi + 2*rcx], ax
    inc     rcx
    jmp     cycle

end:
    mov     rax, r9

    //эпилог
    mov     rsp, rbp
    pop     rbp
    ret
.size add_clamped, .-add_clamped
.section .note.GNU-stack,"",@progbits
