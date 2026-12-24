/* Letras, figuras e vocabulário padrão dentro do próprio programa. */
#ifdef __mips__
  .set nomips16
#endif
  .section .rodata
  .balign 16
  .globl recursos_ini, recursos_fim, palavras_ini, palavras_fim, infantil_ini, infantil_fim
  .hidden recursos_ini, recursos_fim, palavras_ini, palavras_fim, infantil_ini, infantil_fim
recursos_ini: .incbin "dados/recursos.bin"
recursos_fim:
  .balign 16
palavras_ini: .incbin "dados/palavras.txt"
palavras_fim: .byte 0
infantil_ini: .incbin "dados/palavras-infantil.txt"
infantil_fim: .byte 0
  .section .note.GNU-stack,"",%progbits
