# 1. Variáveis do Compilador e Flags
CC = gcc
CFLAGS = -g -Wall -Wextra -Iinclude
LDFLAGS =

# 2. Nome do Executável
EXEC = server

# 3. Pastas
OBJDIR = obj

# 4. Ficheiros Fonte e Objeto
# Encontra *todos* os ficheiros .c dentro da pasta 'src'
SOURCES := $(shell find src -type f -name '*.c')

# Mapeia a árvore de 'src' para 'obj'
OBJECTS := $(patsubst src/%.c, $(OBJDIR)/%.o, $(SOURCES))

# 5. Regras
.PHONY: all clean run

# Regra 'all': cria o executável
all: $(EXEC)

# Linkagem
$(EXEC): $(OBJECTS)
	@echo "Ligando (Linking) o executável..."
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Executável '$(EXEC)' criado com sucesso."

# Regra para compilar cada .c para o .o correspondente
$(OBJDIR)/%.o: src/%.c
	@mkdir -p $(@D)
	@echo "Compilando $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Limpar tudo
clean:
	@echo "A limpar..."
	rm -f $(EXEC)
	rm -rf $(OBJDIR)

# Executar servidor
run: $(EXEC)
	./$(EXEC)
