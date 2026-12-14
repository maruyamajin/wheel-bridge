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
