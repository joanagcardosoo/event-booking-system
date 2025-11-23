# Compilador
CC = gcc

# Flags de compilação
CFLAGS = -Wall -Wextra -Iinclude

# Diretórios
SRC_DIR = src
OBJ_DIR = obj

# Ficheiros fonte
SRC = $(SRC_DIR)/main.c \
      $(SRC_DIR)/tcp_master.c

# Ficheiros objeto
OBJ = $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# Nome do executável
TARGET = server

# Regra principal
all: $(TARGET)

# Criar executável
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Compilar .c para .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Limpar binários e objetos
clean:
	rm -rf $(OBJ_DIR) $(TARGET)

# Limpar apenas objetos
cleanobj:
	rm -rf $(OBJ_DIR)

# Executar o servidor
run: $(TARGET)
	./$(TARGET)
