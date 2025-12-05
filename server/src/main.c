#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

int tcp_clients[MAX_CLIENTS]; // TODO IDK SE QUERO ISTO AQUI ISTO E SO UM PLACEHOLDER

int main(){
    signal(SIGINT, handle_sig);
    setup_server(DEFAULT_PORT);
    run_server_loop();
    // os closes estao no handle_sig. deviam estar em mais algum sitio?
    return 0;
}


/*
int main() {

    int client_fd = init_tcp_master(DEFAULT_PORT);

    if (client_fd < 0) {
        return -1;
    }

    close(client_fd);
    //tenho de fechar o socket master também, mas não a estou a guardar aqui
    // por agora vou fechá-la no init_tcp_master
    return 0;
}*/