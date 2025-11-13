#include "../include/constants.h"
#include "../include/prototypes.h"

// O número do port é 58000 + o número do grupoz
int PORT = 58024;

int main(int argc, char *argv[]) {
    
    int ret = send_udp_message("tejo.tecnico.ulisboa.pt", PORT, "Hello Server", NULL, 0);

    printf("UDP message send returned: %d\n", ret);
    return 0;
}