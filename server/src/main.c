#include "../include/constants.h"
#include "../include/prototypes.h"
#include "../include/globals.h"

int main(){
    setup_server(DEFAULT_PORT);
    run_server_loop();
    //estes closes deviam ser quando se fecha o server, que acho que é so c um signal por isso ns bem como lidar mas assim n ta fixe
    close(tcp_master_socket_fd);
    close(udp_socket_fd);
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