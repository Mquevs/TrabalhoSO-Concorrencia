# Makefile que executa exatamente os três comandos mostrados na imagem

CC = gcc
CFLAGS = -O2 -g
LDFLAGS = -lpthread

all: primeira segunda terceira

primeira:
	$(CC) $(CFLAGS) conc_sem_semap.c -o nosem $(LDFLAGS)

segunda:
	$(CC) $(CFLAGS) sequencial.c -o sequencial $(LDFLAGS)

terceira:
	$(CC) $(CFLAGS) conc_com_semap.c -o semap $(LDFLAGS)

clean:
	rm -f nosem sequencial semap

perfseq:
	sudo perf stat -e cache-references,cache-misses,instructions,cycles ./sequencial
	
perfnosem:
	sudo perf stat -e cache-references,cache-misses,instructions,cycles ./nosem
	
perfsemap:
	sudo perf stat -e cache-references,cache-misses,instructions,cycles ./semap


