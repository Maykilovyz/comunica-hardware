# Comunica para o SF3000
#   make            compila para o console (precisa do compilador; veja README.md)
#   make pc         compila para testar no computador
SDK  ?= $(HOME)/Projetos/sf3000/toolchain/mipsel-buildroot-linux-gnu_sdk-buildroot
OBRA ?= $(HOME)/Projetos/sf3000/construcao
CC_SF = $(SDK)/bin/mips-mti-linux-gnu-gcc
FONTES = $(wildcard src/*.c) src/recursos.S
AVISOS = -Wall -Wextra -Wno-format-truncation -Wno-missing-field-initializers
MIPS = -mips32r2 -mtune=74kc -mfp32 -mhard-float -EL
COMUM = -std=gnu11 -fPIC -fvisibility=hidden $(AVISOS)

console: $(OBRA)/libemu_comunica.so $(OBRA)/bancada-mips
pc: $(OBRA)/comunica-pc.so $(OBRA)/bancada-pc

$(OBRA)/libemu_comunica.so: $(FONTES) src/comunica.h dados/recursos.bin dados/palavras.txt dados/palavras-infantil.txt
	$(CC_SF) $(COMUM) $(MIPS) -O2 -shared -Wl,-soname,libemu_comunica.so -Wl,--no-undefined -o $@ $(FONTES) -s
$(OBRA)/bancada-mips: testes/bancada.c
	$(CC_SF) -std=gnu11 $(MIPS) -O2 -o $@ $< -ldl
$(OBRA)/comunica-pc.so: $(FONTES) src/comunica.h dados/recursos.bin dados/palavras.txt dados/palavras-infantil.txt
	gcc $(COMUM) -DTESTE -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -shared -o $@ $(FONTES)
$(OBRA)/bancada-pc: testes/bancada.c
	gcc -std=gnu11 -O1 -g -fsanitize=address,undefined -Wall -o $@ $< -ldl
.PHONY: console pc
