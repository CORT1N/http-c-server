#ifndef CONFIG_H
#define CONFIG_H

#define BUFFER_SIZE 1024
#define DEFAULT_PORT 9090
#define DEFAULT_WWW_ROOT "./www"
#define DEFAULT_NUM_WORKERS 4
#define DEFAULT_CLIENTS_PER_WORKER 64

typedef struct
{
    int port;
    char www_root[1024];
    int num_workers;
    int clients_per_worker;
} server_config_t;

typedef struct
{
    int id;
    int pipe_fd[2];
    int *clients;
    int num_clients;
    int max_clients;
    server_config_t *cfg;
} worker_t;

void config_init(server_config_t *cfg);
int config_load(server_config_t *cfg, const char *filename);

#endif