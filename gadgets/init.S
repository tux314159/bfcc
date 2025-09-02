#include "../config.h"
movq %rsp, %rbp
movq %rsp, %rcx
subq $MEMORY_SIZE, %rcx
zero:
pushq $0
cmp %rcx, %rsp
ja zero
