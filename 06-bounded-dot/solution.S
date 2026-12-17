        .intel_syntax noprefix

.section .rodata
    .align 16
ones:
    .float 1.0, 1.0, 1.0, 1.0
minus_ones:
    .float -1.0, -1.0, -1.0, -1.0

        .text
        .globl bounded_dot
        .type bounded_dot, @function
bounded_dot:
    //пролог
    push    rbp
    mov     rbp, rsp //rbp - текущий в стеке

    // rdi - a, rsi - b, rdx - n
    // сумму копим в double, во float на n=4096 набегает слишком большая ошибка
    xorpd   xmm0, xmm0 //result, 2 дабла
    movups  xmm4, [rip + ones]
    movups  xmm5, [rip + minus_ones]

cycle:
    cmp     rdx, 4
    jb      final_iteration

    movups  xmm1, [rdi] //загружаем по 4 флоата
    movups  xmm2, [rsi]

    minps   xmm1, xmm4 //a <= 1
    maxps   xmm1, xmm5 //a >= -1

    mulps   xmm1, xmm2

    cvtps2pd xmm2, xmm1 //нижние 2 произведения в дабл
    movhlps xmm1, xmm1 //верхние 2 вниз
    cvtps2pd xmm3, xmm1 //и их в дабл
    addpd   xmm0, xmm2
    addpd   xmm0, xmm3

    add     rdi, 16 //двигаемся на 4 флоата
    add     rsi, 16
    sub     rdx, 4

    jmp     cycle

final_iteration:
    test    rdx, rdx
    jz      end

    movss   xmm1, [rdi] //один флоат
    movss   xmm2, [rsi]

    minss   xmm1, xmm4
    maxss   xmm1, xmm5

    mulss   xmm1, xmm2
    cvtss2sd xmm1, xmm1
    addsd   xmm0, xmm1

    add     rdi, 4 //двигаемся к некст флоату
    add     rsi, 4
    dec     rdx

    jmp     final_iteration

end:
    // складываем 2 дабла в один и переводим обратно во float
    movapd  xmm1, xmm0
    unpckhpd xmm1, xmm1 //верхний дабл вниз
    addsd   xmm0, xmm1
    cvtsd2ss xmm0, xmm0

    //эпилог
    mov     rsp, rbp
    pop     rbp
    ret
.size bounded_dot, .-bounded_dot
.section .note.GNU-stack,"",@progbits
