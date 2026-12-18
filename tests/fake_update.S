# Stand-in for the game's gearbox update (Windows x64 convention): the same
# first 8 bytes, then it records what it saw and returns values in rax and xmm0.
    .intel_syntax noprefix
    .text
    .globl fake_update, fake_update_end
fake_update:
    push r15
    push r14
    push r13
    push r12
    mov eax, dword ptr [rcx+0xd8]
    mov dword ptr [rcx+0x100], eax      # highest allowed gear, as the function saw it
    mov eax, dword ptr [rcx+0xdc]
    mov dword ptr [rcx+0x104], eax      # lowest allowed gear
    movss dword ptr [rcx+0x108], xmm1   # throttle argument
    movss dword ptr [rcx+0x10c], xmm3   # top speed argument
    movss xmm4, dword ptr [rsp+0x48]    # 5th argument: [rsp+0x28] at entry, +4 pushes
    movss dword ptr [rcx+0x110], xmm4
    mov r12, 0x1111                     # clobber nonvolatiles (restored by the pops)
    movabs rax, 0x123456789ABCDEF0
    movss xmm0, xmm1
    addss xmm0, xmm1                    # returns 2 x throttle in xmm0
    pop r12
    pop r13
    pop r14
    pop r15
    ret
fake_update_end:

# call_known(fn, gb, after): calls fn(gb, 0.25f, 78.5f, 628.3f, 400.0f) the
# Windows x64 way with known values in every non-volatile register, then
# stores what those registers hold after the call in after[0..7] (rbx, rbp,
# rsi, rdi, r12, r13, r14, r15). Called from C++ the Linux (System V) way.
    .globl call_known
call_known:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    push rdx                            # after[]
    sub rsp, 0x30                       # shadow space, 5th argument, alignment
    mov rax, rdi                        # fn
    mov rcx, rsi                        # gb
    mov edx, 0x3e800000                 # 0.25f
    movd xmm1, edx
    mov edx, 0x429d0000                 # 78.5f
    movd xmm2, edx
    mov edx, 0x441d1333                 # 628.3f
    movd xmm3, edx
    mov edx, 0x43c80000                 # 400.0f
    mov dword ptr [rsp+0x20], edx
    movabs rbx, 0x1111111111111111
    movabs rbp, 0x2222222222222222
    movabs rsi, 0x3333333333333333
    movabs rdi, 0x4444444444444444
    movabs r12, 0x5555555555555555
    movabs r13, 0x6666666666666666
    movabs r14, 0x7777777777777777
    movabs r15, 0x0123456789ABCDEF
    call rax
    mov rax, qword ptr [rsp+0x30]       # after[]
    mov qword ptr [rax], rbx
    mov qword ptr [rax+0x08], rbp
    mov qword ptr [rax+0x10], rsi
    mov qword ptr [rax+0x18], rdi
    mov qword ptr [rax+0x20], r12
    mov qword ptr [rax+0x28], r13
    mov qword ptr [rax+0x30], r14
    mov qword ptr [rax+0x38], r15
    add rsp, 0x38
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret

    .section .note.GNU-stack,"",@progbits
