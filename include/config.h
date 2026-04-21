#ifndef CONFIG_H
#define CONFIG_H

#define PORT 9090
#define WWW_ROOT "./www"
#define BUFFER_SIZE 1024
#define NUM_WORKERS 4
#define CLIENTS_PER_WORKER 64

typedef struct
{
    int id;
    int pipe_fd[2];
    int clients[CLIENTS_PER_WORKER];
    int num_clients;
} worker_t;

#endif