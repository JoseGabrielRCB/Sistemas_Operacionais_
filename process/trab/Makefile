# Nome do executável
TARGET = programa

# Compilador
CC = gcc

# Flags de compilação
CFLAGS = -Wall -g

# Arquivos-fonte
SRCS = main.c 

# Arquivos objeto (gerados automaticamente a partir de SRCS)
OBJS = $(SRCS:.c=.o)

# Regra principal
all: $(TARGET)

# Como gerar o executável
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Regra para remover arquivos temporários
clean:
	rm -f $(TARGET) *.o

# Regra para forçar recompilação
rebuild: clean all
