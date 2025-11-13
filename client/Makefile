# 1. Variáveis do Compilador e Flags
CC = gcc
CFLAGS = -g -Wall -Iinclude
LDFLAGS =

# 2. Nome do Executável
EXEC = user

# 3. Pastas
OBJDIR = obj

# 4. Ficheiros Fonte e Objeto
# Encontra *todos* os ficheiros .c dentro da pasta 'src'
SOURCES := $(shell find src -type f -name '*.c')

# Mapeia a árvore de 'src' para 'obj'
# Ex: src/main.c       -> obj/main.o
# Ex: src/tcp/tcp.c    -> obj/tcp/tcp.o
# Ex: src/udp/udp.c    -> obj/udp/udp.o
OBJECTS := $(patsubst src/%.c, $(OBJDIR)/%.o, $(SOURCES))

# 5. Regras (Targets)
.PHONY: all clean

# Regra 'all': O que fazer por defeito
all: $(EXEC)

# Regra para criar o executável (Linkagem)
# Depende de todos os ficheiros objeto
$(EXEC): $(OBJECTS)
	@echo "Ligando (Linking) o executável..."
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Executável '$(EXEC)' criado com sucesso."

# Regra de compilação explícita
# Esta regra diz ao 'make' como criar um ficheiro em 'obj'
# a partir de um ficheiro correspondente em 'src'.
# Ex: Como criar 'obj/tcp/tcp.o' a partir de 'src/tcp/tcp.c'
$(OBJDIR)/%.o: src/%.c
	@mkdir -p $(@D) # Cria a pasta de destino (ex: 'obj/tcp') se não existir
	@echo "Compilando $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Regra 'clean': Para apagar os ficheiros gerados
clean:
	@echo "A limpar..."
	rm -f $(EXEC)
	rm -rf $(OBJDIR)