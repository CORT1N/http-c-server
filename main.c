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
    address.sin_port = htons(PORT);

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

    worker_t workers[NUM_WORKERS];
    pthread_t tids[NUM_WORKERS];

    for (int i = 0; i < NUM_WORKERS; i++)
    {
        workers[i].id = i;
        workers[i].num_clients = 0;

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
           PORT, NUM_WORKERS);
    printf("Test it with: nc 127.0.0.1 %d or with your web browser\n\n", PORT);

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

        next_worker = (next_worker + 1) % NUM_WORKERS;
    }

    close(server_fd);
    return 0;
}
