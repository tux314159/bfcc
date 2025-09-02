cmpb $0, (%rsp)
jz end
movq $0xbebafecaefbeadde, %rbx
jmp *%rbx
end:
nop
