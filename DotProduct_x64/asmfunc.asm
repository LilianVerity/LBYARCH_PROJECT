; asmfunc.asm
; Dot product kernel using scalar SIMD registers (xmm) and
; scalar SIMD floating-point instructions (movsd, mulsd, addsd).
;
; void asmdot(long long int n, double* A, double* B, double* sdot);
;
; Windows x64 calling convention:
;   rcx = n, rdx = A, r8 = B, r9 = sdot
; Only volatile registers are used (rax, xmm0, xmm1), so nothing needs saving.

section .data
    zero dq 0.0

section .text
bits 64
default rel
global asmdot

asmdot:
    movsd xmm0, [zero]          ; xmm0 = 0.0 (running sum)
    xor   rax, rax              ; rax = 0 (loop index i)

loop_dot:
    cmp   rax, rcx              ; compare i with n
    jge   end_dot               ; if i >= n, exit loop

    movsd xmm1, [rdx + rax*8]   ; xmm1 = A[i]
    mulsd xmm1, [r8 + rax*8]    ; xmm1 = A[i] * B[i]
    addsd xmm0, xmm1            ; sum += A[i] * B[i]

    inc   rax                   ; i++
    jmp   loop_dot

end_dot:
    movsd [r9], xmm0            ; *sdot = sum
    ret