cmpb $0, (%rsp)
jnz end
movq $0xbebafecaefbeadde, %rbx
jmp *%rbx
end:
nop
