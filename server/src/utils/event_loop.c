#include "../../include/prototypes.h"
#include "../../include/constants.h"
#include "../../include/globals.h"

/**
 * @brief Main execution loop of the Event Reservation Server.
 *
 * This function manages the core event loop using select() to monitor both 
 * UDP and TCP sockets simultaneously. It initializes the master file descriptor 
 * sets and enters a loop that continues until a shutdown signal is received.
 * * Logic flow:
 * 1. Monitors sockets for incoming data or new connections.
 * 2. Handles UDP packets by offloading them to the Thread Pool task queue.
 * 3. Handles new TCP connections by accepting them and pushing the new socket to the Thread Pool.
 * 4. Implements safe signal handling to allow for a graceful shutdown.
 */
void run_server_loop() {
    // Initialize Master Sets: Monitor both UDP and TCP listening sockets
    FD_ZERO(&settings.read_fds);
    FD_SET(settings.udp_socket, &settings.read_fds);
    FD_SET(settings.tcp_socket, &settings.read_fds);

    // Initial Max File Descriptor for select()
    settings.max_fd = (settings.udp_socket > settings.tcp_socket) ? settings.udp_socket : settings.tcp_socket;

    while (!stop_server) {
        // select() is destructive, so we use a temporary set
        settings.temp_fds = settings.read_fds;

        // Block until UDP data arrives or a new TCP connection is requested
        int activity = select(settings.max_fd + 1, &settings.temp_fds, NULL, NULL, NULL);

        if (activity < 0) {
            // Check if select was interrupted by a signal (e.g., CTRL+C)
            if (errno == EINTR) {
                // If shutdown flag was set by handler, exit loop safely
                if (stop_server) break;
                continue; // Otherwise, resume monitoring
            }
            // Fatal socket error
            perror("[Fatal] Select error");
            break;
        }

        /* --- CASE 1: INCOMING UDP PACKET --- */
        if (FD_ISSET(settings.udp_socket, &settings.temp_fds)) {
            char buffer[NET_BUFFER_SIZE];
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);

            ssize_t n = recvfrom(settings.udp_socket, buffer, sizeof(buffer)-1, 0, (struct sockaddr *)&client_addr, &addr_len);
            
            if (n > 0) {
                buffer[n] = '\0'; // Ensure string termination
                // Offload request processing to a worker thread
                push_task(JOB_UDP, settings.udp_socket, buffer, client_addr);
            }
            else if (n < 0) {
                // Ignore standard interruptions and try again
                if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK) {
                    perror("[UDP] Recvfrom error");
                }
            }
        }

        /* --- CASE 2: NEW TCP CONNECTION (Master Listening Socket) --- */
        if (FD_ISSET(settings.tcp_socket, &settings.temp_fds)) {
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);
            
            int new_fd = accept(settings.tcp_socket, (struct sockaddr *)&client_addr, &addr_len);
            
            if (new_fd >= 0) {
                // Hand over the new client socket to the Thread Pool
                // Task queue management prevents blocking the main loop
                if (push_task(JOB_TCP, new_fd, NULL, (struct sockaddr_in){0}) < 0) {
                    close(new_fd); // Close if queue is full
                }
            } else {
                perror("[Main] Accept error");
            }
        }
    }
}