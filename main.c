#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#include "config.h"
#include "worker.h"

int main(void)
{
    server_config_t cfg;
    config_init(&cfg);
    config_load(&cfg, "server.conf");

    int server_fd, client_fd;
    struct sockaddr_in address;
    socklen_t addrlen;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(cfg.port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 5) < 0)
    {
        perror("listen");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    worker_t *workers = malloc(sizeof(worker_t) * cfg.num_workers);
    pthread_t *tids = malloc(sizeof(pthread_t) * cfg.num_workers);

    if (!workers || !tids)
    {
        perror("malloc");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < cfg.num_workers; i++)
    {
        workers[i].id = i;
        workers[i].num_clients = 0;
        workers[i].max_clients = cfg.clients_per_worker;
        workers[i].cfg = &cfg;
        workers[i].clients = malloc(sizeof(int) * cfg.clients_per_worker);

        if (!workers[i].clients)
        {
            perror("malloc");
            close(server_fd);
            exit(EXIT_FAILURE);
        }

        if (pipe(workers[i].pipe_fd) < 0)
        {
            perror("pipe");
            exit(EXIT_FAILURE);
        }

        if (pthread_create(&tids[i], NULL, worker_loop, &workers[i]) != 0)
        {
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }

        pthread_detach(tids[i]);
    }

    printf("[POOL] HTTP server bind on port %d (%d workers)\n",
           cfg.port, cfg.num_workers);
    printf("Root: %s\n", cfg.www_root);

    int next_worker = 0;

    while (1)
    {
        addrlen = sizeof(address);
        client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);
        if (client_fd < 0)
        {
            perror("accept");
            continue;
        }

        printf("[Main] Client %s:%d → Worker %d\n",
               inet_ntoa(address.sin_addr), ntohs(address.sin_port),
               next_worker);

        write(workers[next_worker].pipe_fd[1], &client_fd, sizeof(client_fd));

        next_worker = (next_worker + 1) % cfg.num_workers;
    }

    close(server_fd);
    return 0;
}
