.global vector_add
.global vector_sub
.global vector_dot

vector_add:
    # %rdi is the target array
    # %rsi is the weight row to be added
    # %rdx is the length

    mov  $0, %r10

vadd_loop:

    vmovdqu  (%rsi),    %ymm0
    vmovdqu  32(%rsi),  %ymm1
    vmovdqu  64(%rsi),  %ymm2
    vmovdqu  96(%rsi),  %ymm3
    vmovdqu  128(%rsi), %ymm4
    vmovdqu  160(%rsi), %ymm5
    vmovdqu  192(%rsi), %ymm6
    vmovdqu  224(%rsi), %ymm7

    vmovdqu  (%rdi),    %ymm8
    vmovdqu  32(%rdi),  %ymm9
    vmovdqu  64(%rdi),  %ymm10
    vmovdqu  96(%rdi),  %ymm11
    vmovdqu  128(%rdi), %ymm12
    vmovdqu  160(%rdi), %ymm13
    vmovdqu  192(%rdi), %ymm14
    vmovdqu  224(%rdi), %ymm15

    vpaddw    %ymm0, %ymm8, %ymm8
    vpaddw    %ymm1, %ymm9, %ymm9
    vpaddw    %ymm2, %ymm10, %ymm10
    vpaddw    %ymm3, %ymm11, %ymm11
    vpaddw    %ymm4, %ymm12, %ymm12
    vpaddw    %ymm5, %ymm13, %ymm13
    vpaddw    %ymm6, %ymm14, %ymm14
    vpaddw    %ymm7, %ymm15, %ymm15

    vmovdqu  %ymm8, (%rdi)
    vmovdqu  %ymm9, 32(%rdi)
    vmovdqu  %ymm10, 64(%rdi)
    vmovdqu  %ymm11, 96(%rdi)
    vmovdqu  %ymm12, 128(%rdi)
    vmovdqu  %ymm13, 160(%rdi)
    vmovdqu  %ymm14, 192(%rdi)
    vmovdqu  %ymm15, 224(%rdi)

    add   $256, %rdi
    add   $256, %rsi
    add   $256, %r10

    cmp   %rdx, %r10
    jne   vadd_loop
vadd_end:
    ret

vector_sub:
    # %rdi is the target array
    # %rsi is the weight row to be added
    # %rdx is the length

    mov  $0, %r10

vsub_loop:

    vmovdqu  (%rsi),    %ymm0
    vmovdqu  32(%rsi),  %ymm1
    vmovdqu  64(%rsi),  %ymm2
    vmovdqu  96(%rsi),  %ymm3
    vmovdqu  128(%rsi), %ymm4
    vmovdqu  160(%rsi), %ymm5
    vmovdqu  192(%rsi), %ymm6
    vmovdqu  224(%rsi), %ymm7

    vmovdqu  (%rdi),    %ymm8
    vmovdqu  32(%rdi),  %ymm9
    vmovdqu  64(%rdi),  %ymm10
    vmovdqu  96(%rdi),  %ymm11
    vmovdqu  128(%rdi), %ymm12
    vmovdqu  160(%rdi), %ymm13
    vmovdqu  192(%rdi), %ymm14
    vmovdqu  224(%rdi), %ymm15

    vpsubw    %ymm0, %ymm8, %ymm8
    vpsubw    %ymm1, %ymm9, %ymm9
    vpsubw    %ymm2, %ymm10, %ymm10
    vpsubw    %ymm3, %ymm11, %ymm11
    vpsubw    %ymm4, %ymm12, %ymm12
    vpsubw    %ymm5, %ymm13, %ymm13
    vpsubw    %ymm6, %ymm14, %ymm14
    vpsubw    %ymm7, %ymm15, %ymm15

    vmovdqu  %ymm8, (%rdi)
    vmovdqu  %ymm9, 32(%rdi)
    vmovdqu  %ymm10, 64(%rdi)
    vmovdqu  %ymm11, 96(%rdi)
    vmovdqu  %ymm12, 128(%rdi)
    vmovdqu  %ymm13, 160(%rdi)
    vmovdqu  %ymm14, 192(%rdi)
    vmovdqu  %ymm15, 224(%rdi)

    add   $256, %rdi
    add   $256, %rsi
    add   $256, %r10

    cmp   %rdx, %r10
    jne    vsub_loop
vsub_end:
    ret

vector_dot:
    # %rdi is vector1
    # %rsi is vector2
    # %rdx is the length

    xor  %rax, %rax
    mov  $0, %r10
vdot_loop:

    vmovdqu  (%rdi),    %ymm0
    vmovdqu  32(%rdi),  %ymm1
    vmovdqu  64(%rdi),  %ymm2
    vmovdqu  96(%rdi),  %ymm3
    vmovdqu  128(%rdi), %ymm4
    vmovdqu  160(%rdi), %ymm5
    vmovdqu  192(%rdi), %ymm6
    vmovdqu  224(%rdi), %ymm7

    vmovdqu  (%rsi),    %ymm8
    vmovdqu  32(%rsi),  %ymm9
    vmovdqu  64(%rsi),  %ymm10
    vmovdqu  96(%rsi),  %ymm11
    vmovdqu  128(%rsi), %ymm12
    vmovdqu  160(%rsi), %ymm13
    vmovdqu  192(%rsi), %ymm14
    vmovdqu  224(%rsi), %ymm15

    # clamp
    vpmaxsw  zvec(%rip), %ymm0, %ymm0
    vpmaxsw  zvec(%rip), %ymm1, %ymm1
    vpmaxsw  zvec(%rip), %ymm2, %ymm2
    vpmaxsw  zvec(%rip), %ymm3, %ymm3
    vpmaxsw  zvec(%rip), %ymm4, %ymm4
    vpmaxsw  zvec(%rip), %ymm5, %ymm5
    vpmaxsw  zvec(%rip), %ymm6, %ymm6
    vpmaxsw  zvec(%rip), %ymm7, %ymm7

    vpminsw  qavec(%rip), %ymm0, %ymm0
    vpminsw  qavec(%rip), %ymm1, %ymm1
    vpminsw  qavec(%rip), %ymm2, %ymm2
    vpminsw  qavec(%rip), %ymm3, %ymm3
    vpminsw  qavec(%rip), %ymm4, %ymm4
    vpminsw  qavec(%rip), %ymm5, %ymm5
    vpminsw  qavec(%rip), %ymm6, %ymm6
    vpminsw  qavec(%rip), %ymm7, %ymm7

    # dot product
    vpmaddwd  %ymm0, %ymm8, %ymm8
    vpmaddwd  %ymm1, %ymm9, %ymm9
    vpaddd    %ymm9,  %ymm8,  %ymm8
    
    vpmaddwd  %ymm2, %ymm10, %ymm10
    vpmaddwd  %ymm3, %ymm11, %ymm11
    vpaddd    %ymm11, %ymm10, %ymm10
    vpaddd    %ymm10, %ymm8,  %ymm8

    vpmaddwd  %ymm4, %ymm12, %ymm12
    vpmaddwd  %ymm5, %ymm13, %ymm13
    vpaddd    %ymm13, %ymm12, %ymm12

    vpmaddwd  %ymm6, %ymm14, %ymm14
    vpmaddwd  %ymm7, %ymm15, %ymm15
    vpaddd    %ymm15, %ymm14, %ymm14
    vpaddd    %ymm14, %ymm12, %ymm12
    vpaddd    %ymm12, %ymm8,  %ymm8

    vextracti128 $1, %ymm8, %xmm1
    vpaddd       %xmm1, %xmm8, %xmm0
    vpshufd      $0x4E, %xmm0, %xmm1
    vpaddd       %xmm1, %xmm0, %xmm0
    vpshufd      $0xB1, %xmm0, %xmm1
    vpaddd       %xmm1, %xmm0, %xmm0
    vmovd        %xmm0, %ecx
    movslq       %ecx,  %rcx
    add          %rcx,  %rax

    # increment content
    add   $256, %rdi
    add   $256, %rsi
    add   $256, %r10

    cmp    %rdx, %r10
    jne    vdot_loop

vdot_end:
    vzeroupper
    ret

qavec:  .byte 0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00,0xFF,0x00
zvec:   .byte 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00

.section .note.GNU-stack,"",@progbits
