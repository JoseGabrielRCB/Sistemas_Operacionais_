# Nome do executável
TARGET = main

# Compilador
CC = gcc

# Flags de compilação e linkagem
CFLAGS = -Wall -O2 -pthread

# Arquivos fonte
SRCS = main.c

# Arquivos objeto
OBJS = $(SRCS:.c=.o)

# Regra padrão
all: $(TARGET)

# Regra para gerar o executável
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Regra para gerar os arquivos objeto
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpeza dos arquivos gerados
clean:
	rm -f $(TARGET) $(OBJS)
