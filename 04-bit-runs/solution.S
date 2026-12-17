        .intel_syntax noprefix
        .text
        .globl bit_runs
        .type bit_runs, @function
bit_runs:
    //пролог
    push    rbp
    mov     rbp, rsp //rbp - текущий в стеке

    xor     eax, eax //ответ

    // начало серии - это единица, у которой справа ноль
    mov     rdx, rdi
    shl     rdx, 1 //сдвинули, чтобы под каждым битом был его правый сосед
    not     rdx
    and     rdi, rdx //остались только начала серий

cycle:
    test    rdi, rdi
    jz      end

    lea     rcx, [rdi - 1]
    and     rdi, rcx //убираем младшую единицу
    inc     eax

    jmp     cycle

end:
    //эпилог
    mov     rsp, rbp
    pop     rbp
    ret
.size bit_runs, .-bit_runs
.section .note.GNU-stack,"",@progbits
