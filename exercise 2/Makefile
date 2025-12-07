CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = -pthread -lm

PROGRAM = statistics_complete
SRC = statistics_complete.c

# Compilar
all: $(PROGRAM)

$(PROGRAM): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Executar
run: $(PROGRAM)
	./$(PROGRAM)

# Limpeza
clean:
	rm -f $(PROGRAM) *.o

# Informações do sistema
info:
	@echo "Sistema: $$(uname -s)"
	@echo "Arquitetura: $$(uname -m)"
	@echo "Compilador: $(CC)"

.PHONY: all run clean info
