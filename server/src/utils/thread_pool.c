#include "../../include/constants.h"
#include "../../include/prototypes.h"
#include "../../include/globals.h"

// Encapsulated task queue management
static TaskQueue task_queue = { .count = 0, .front = 0, .rear = 0 };
static pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t queue_cond = PTHREAD_COND_INITIALIZER;
static pthread_t *thread_pool = NULL;

/**
 * @brief Worker thread routine that consumes tasks from the queue.
 *
 * This function runs in an infinite loop, waiting for the condition variable 
 * to signal that a new task is available. It handles both UDP and TCP jobs.
 * * @param arg Unused thread argument.
 * @return NULL.
 */
void *worker_thread(void *arg) {
    (void)arg;
    int status = NO_ERR;
    while (TRUE) {
        Task task;

        // 1. Acquire Task from the circular buffer
        pthread_mutex_lock(&queue_mutex);

        while (task_queue.count == 0) {
            pthread_cond_wait(&queue_cond, &queue_mutex);
        }
        
        task = task_queue.tasks[task_queue.front];
        task_queue.front = (task_queue.front + 1) % MAX_TASK_QUEUE;
        task_queue.count--;
        
        pthread_mutex_unlock(&queue_mutex);

        // 2. Process the task based on its type
        if (task.type == JOB_UDP) {
            // Process UDP request and handle internal errors
            status = process_udp_request(settings.udp_socket, &task.client_addr, task.addr_len, task.udp_data); 
            if (status) handle_udp_error(status);
        }
        else if (task.type == JOB_TCP) {
            // Process TCP session and ensure the socket is closed afterward
            status = process_tcp_request(task.socket_fd);
            if (status) handle_tcp_error(status); 

            close(task.socket_fd);
        }
    }
    return NULL;
}

/**
 * @brief Initializes the thread pool and spawns worker threads.
 * * @param num_threads Number of threads to create in the pool.
 * @return 0 on success, or an error code (ERR_MALLOC_FAIL, ERR_THREAD_CREATE).
 */
int init_thread_pool(int num_threads) {
    // 1. Allocate memory for thread identifiers
    thread_pool = malloc(sizeof(pthread_t) * num_threads);
    if (!thread_pool) return ERR_MALLOC_FAIL;

    // 2. Spawn the threads
    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&thread_pool[i], NULL, worker_thread, NULL) != 0) {
            free(thread_pool); 
            return ERR_THREAD_CREATE;
        }
    }

    return 0;
}

/**
 * @brief Adds a new task to the queue and signals a waiting worker.
 * * @param type Job type (JOB_UDP or JOB_TCP).
 * @param fd File descriptor associated with the request.
 * @param data Optional payload (used for UDP data).
 * @param addr Client address structure for UDP responses.
 * @return 0 on success, -1 if the queue is full.
 */
int push_task(TaskType type, int fd, char *data, struct sockaddr_in addr) {
    pthread_mutex_lock(&queue_mutex);

    // Check if the circular buffer has space
    if (task_queue.count < MAX_TASK_QUEUE) {
        int r = task_queue.rear;
        task_queue.tasks[r].type = type;
        task_queue.tasks[r].socket_fd = fd;
        task_queue.tasks[r].client_addr = addr;
        task_queue.tasks[r].addr_len = sizeof(addr);
        
        // Safely copy UDP payload if provided
        if (data) {
            strncpy(task_queue.tasks[r].udp_data, data, NET_BUFFER_SIZE - 1);
            task_queue.tasks[r].udp_data[NET_BUFFER_SIZE - 1] = '\0';
        } else {
            task_queue.tasks[r].udp_data[0] = '\0';        
        }
        
        task_queue.rear = (task_queue.rear + 1) % MAX_TASK_QUEUE;
        task_queue.count++;
        
        pthread_mutex_unlock(&queue_mutex);
        pthread_cond_signal(&queue_cond); // Wake up one worker
        return 0;
    } else {
        // Queue saturation handling
        fprintf(stderr, "[Pool] Warning: Task queue full! Dropping request.\n");
        pthread_mutex_unlock(&queue_mutex);
        return -1;
    }
}