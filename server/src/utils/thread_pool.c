#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// Ninguém fora deste ficheiro consegue ver ou estragar isto.
static TaskQueue task_queue = { .count = 0, .front = 0, .rear = 0 };
static pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queue_cond = PTHREAD_COND_INITIALIZER;
static pthread_t *thread_pool = NULL;

void *worker_thread(void *arg) {
    (void)arg;
    int status = NO_ERR;
    while (TRUE) {
        Task task;

        // 1. Pegar Trabalho
        pthread_mutex_lock(&queue_mutex);

        while (task_queue.count == 0) 
            pthread_cond_wait(&queue_cond, &queue_mutex);
        
        task = task_queue.tasks[task_queue.front];
        task_queue.front = (task_queue.front + 1) % MAX_TASK_QUEUE;
        task_queue.count--;
        
        pthread_mutex_unlock(&queue_mutex);

        // 2. Processar TODO ACHO Q É AQUI Q TEM QUE DAR OS ERRORS
        if (task.type == JOB_UDP) {
            status = process_udp_request(settings.udp_socket, &task.client_addr, task.addr_len, task.udp_data); 
            if (status) handle_udp_error(status); // TODO FAZER ERROR HANDLING AQUI
            
            if (settings.verbose_mode) {
                char ip_str[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(task.client_addr.sin_addr), ip_str, INET_ADDRSTRLEN); // INET_NTOP não é thread-safe

                printf("[Thread] Processed UDP Task from %s:%d.\n", ip_str, ntohs(task.client_addr.sin_port));
            }
        }
        else if (task.type == JOB_TCP) {
            status = process_tcp_request(task.socket_fd); // TODO ACHO Q É AQUI Q LIDO COM OS ERROS NO STATUS
            if (status) handle_tcp_error(status); // TODO FAZER ERROR HANDLING AQUI

            close(task.socket_fd);
            
            if (settings.verbose_mode) {
                printf("[Thread] Processed TCP Task on socket %d.\n", task.socket_fd);
                printf("[Thread] Closed TCP Client %d.\n", task.socket_fd);
                }
        }
    }
    return NULL; // TODO PORQUE ????
}



int init_thread_pool(int num_threads) {
    // 1. Alocar memória para o array de IDs
    thread_pool = malloc(sizeof(pthread_t) * num_threads);
    if (!thread_pool) return ERR_MALLOC_FAIL;

    // 2. Criar as Threads
    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&thread_pool[i], NULL, worker_thread, NULL) != 0) {
            free(thread_pool); 
            return ERR_THREAD_CREATE;
        }
    }

    // 3. Sucesso
    if (settings.verbose_mode) 
        printf("[System] Thread Pool initialized with %d threads.\n", num_threads);

    return 0;
}

int push_task(TaskType type, int fd, char *data, struct sockaddr_in addr) {
    pthread_mutex_lock(&queue_mutex);

    if (task_queue.count < MAX_TASK_QUEUE) {
        int r = task_queue.rear;
        task_queue.tasks[r].type = type;
        task_queue.tasks[r].socket_fd = fd;
        task_queue.tasks[r].client_addr = addr;
        task_queue.tasks[r].addr_len = sizeof(addr);
        
        if (data) {
            strncpy(task_queue.tasks[r].udp_data, data, NET_BUFFER_SIZE - 1);
            task_queue.tasks[r].udp_data[NET_BUFFER_SIZE - 1] = '\0';
        } else {
            task_queue.tasks[r].udp_data[0] = '\0';        
        }
        
        task_queue.rear = (task_queue.rear + 1) % MAX_TASK_QUEUE;
        task_queue.count++;
        
        pthread_mutex_unlock(&queue_mutex);
        pthread_cond_signal(&queue_cond);
        return 0;
    } else {
        fprintf(stderr, "[Pool] Warning: Task queue full! Dropping request.\n");
        pthread_mutex_unlock(&queue_mutex);
        return -1; // TRATAR DE ERROS NO ERRORS.C TODO
    }
}