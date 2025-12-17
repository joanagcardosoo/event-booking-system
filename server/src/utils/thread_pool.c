#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// Variáveis da Pool TODO INICIAR ISTO NO MAIN ????
TaskQueue task_queue = { .count = 0, .front = 0, .rear = 0 };
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queue_cond = PTHREAD_COND_INITIALIZER;
pthread_t *thread_pool = NULL;

void *worker_thread(void *arg) {
    (void)arg; 
    while (1) {
        Task task;

        // 1. Pegar Trabalho
        pthread_mutex_lock(&queue_mutex);
        while (task_queue.count == 0) {
            pthread_cond_wait(&queue_cond, &queue_mutex);
        }
        
        task = task_queue.tasks[task_queue.front];
        task_queue.front = (task_queue.front + 1) % MAX_TASK_QUEUE;
        task_queue.count--;
        
        pthread_mutex_unlock(&queue_mutex);

        // 2. Processar
        if (task.type == JOB_UDP) {
            process_udp_request(settings.udp_socket, &task.client_addr, 
                              task.addr_len, task.udp_data); 
            // porque nao aqui nao mandar só a struct TASK e depois lá desfaze-la? isto assumindo que podemos ir buscar o fd a task.socket_fd  
        } 
        else if (task.type == JOB_TCP) {
            // A thread lê, processa e responde
            printf("[Thread] Processing TCP Client %d.\n", task.socket_fd);
            process_tcp_request(task.socket_fd);
            
            // FIM DA TRANSAÇÃO: FECHAR O SOCKET OBRIGATORIAMENTE
            // O enunciado exige fechar a conexão após a resposta.
            close(task.socket_fd);
            
            if (settings.verbose_mode) 
                printf("[Thread] Closed TCP Client %d.\n", task.socket_fd);
        }
    }
    return NULL;
}

// ... (init_thread_pool e push_task mantêm-se iguais) ...
// Copia o resto do ficheiro que já tinhas para baixo.
void init_thread_pool(int num_threads) {
    thread_pool = malloc(sizeof(pthread_t) * num_threads);
    for (int i = 0; i < num_threads; i++) {
        pthread_create(&thread_pool[i], NULL, worker_thread, NULL);
    }
    printf("[Pool] %d threads created.\n", num_threads);
}

void push_task(TaskType type, int fd, char *data, struct sockaddr_in addr) {
    pthread_mutex_lock(&queue_mutex);

    if (task_queue.count < MAX_TASK_QUEUE) {
        int r = task_queue.rear;
        task_queue.tasks[r].type = type;
        task_queue.tasks[r].socket_fd = fd;
        task_queue.tasks[r].client_addr = addr;
        task_queue.tasks[r].addr_len = sizeof(addr);
        
        if (data) strncpy(task_queue.tasks[r].udp_data, data, MAX_UDP_BUFFER); // O chat disse que se len de data == max_udp_buffer dps n passava o \0, lidar? TODO 
        else task_queue.tasks[r].udp_data[0] = '\0';        
        
        task_queue.rear = (task_queue.rear + 1) % MAX_TASK_QUEUE;
        task_queue.count++;
        
        pthread_cond_signal(&queue_cond);
    } else {
        printf("[Pool] Warning: Task queue full!\n");
    }
    
    pthread_mutex_unlock(&queue_mutex);
}