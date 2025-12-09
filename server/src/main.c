#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

int tcp_clients[MAX_CLIENTS]; // TODO IDK SE QUERO ISTO AQUI ISTO E SO UM PLACEHOLDER
int tcp_master_socket_fd = -1;
int udp_socket_fd = -1;

int main(){
    signal(SIGINT, handle_sig);
    setup_server(DEFAULT_PORT);
    run_server_loop();
    // os closes estao no handle_sig. deviam estar em mais algum sitio?
    return 0;
}
