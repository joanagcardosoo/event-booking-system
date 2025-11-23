#include "../include/constants.h"
#include "../include/prototypes.h"

int main() {

    int client_fd = init_tcp_master(DEFAULT_PORT);

    if (client_fd < 0) {
        return -1;
    }

    close(client_fd);
    //tenho de fechar o socket master também, mas não a estou a guardar aqui
    // por agora vou fechá-la no init_tcp_master
    return 0;
}