[BITS 32]
[global _start]
[extern kernel_main]

call kernel_main
jmp $