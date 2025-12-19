# --- Makefile Geral ---

# Variáveis para facilitar a manutenção
SERVER_DIR = server
CLIENT_DIR = client

.PHONY: all server client run-server run-client clean help

# Compila tudo (Servidor e Cliente)
all: server client
	@echo "   Build dos componentes completa!  "

# Compila apenas o servidor entrando na pasta 'server'
server:
	@echo "Compilando o Servidor..."
	@$(MAKE) -C $(SERVER_DIR) --no-print-directory

# Compila apenas o cliente entrando na pasta 'client'
client:
	@echo "Compilando o Cliente..."
	@echo "Lembre-se de colocar as imagens na pasta do cliente para os testes!"
	@$(MAKE) -C $(CLIENT_DIR) --no-print-directory

# Executa o servidor. Exemplo: make run-server ARGS="-p 58061 -v"
run-server:
	@$(MAKE) -C $(SERVER_DIR) run ARGS="$(ARGS)" --no-print-directory

# Executa o cliente. Exemplo: make run-client ARGS="-p 58061"
run-client:
	@$(MAKE) -C $(CLIENT_DIR) run ARGS="$(ARGS)" --no-print-directory

# Limpa os objetos e executáveis de ambas as pastas
clean:
	@echo "Limpando ficheiros temporários..."
	@$(MAKE) -C $(SERVER_DIR) clean --no-print-directory
	@$(MAKE) -C $(CLIENT_DIR) clean --no-print-directory
	@echo "Limpeza concluída!"

# Ajuda rápida para comandos
help:
	@echo "Comandos disponíveis:"
	@echo "  make             - Compila servidor e cliente"
	@echo "  make server      - Compila apenas o servidor"
	@echo "  make client      - Compila apenas o cliente"
	@echo "  make clean       - Remove binários e objetos"
	@echo "  make run-server ARGS='-v' - Executa o servidor com argumentos"