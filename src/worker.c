#include <pthread.h>
#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>

#include "config.h"
#include "http.h"
#include "worker.h"

void *worker_loop(void *arg)
{
    worker_t *w = (worker_t *)arg;
    int pipe_read = w->pipe_fd[0];

    printf("[Worker %d] Started (thread %lu)\n", w->id,
           (unsigned long)pthread_self());

    while (1)
    {
        fd_set readfds;
        FD_ZERO(&readfds);

        FD_SET(pipe_read, &readfds);
        int max_fd = pipe_read;

        for (int i = 0; i < w->num_clients; i++)
        {
            FD_SET(w->clients[i], &readfds);
            if (w->clients[i] > max_fd)
                max_fd = w->clients[i];
        }

        int activity = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        if (activity < 0)
        {
            perror("select (worker)");
            break;
        }

        if (FD_ISSET(pipe_read, &readfds))
        {
            int new_fd;
            ssize_t r = read(pipe_read, &new_fd, sizeof(new_fd));
            if (r == sizeof(new_fd))
            {
                if (w->num_clients < w->max_clients)
                {
                    w->clients[w->num_clients++] = new_fd;
                    printf("[Worker %d] New client fd=%d (total: %d)\n",
                           w->id, new_fd, w->num_clients);
                }
                else
                {
                    printf("[Worker %d] Full, client fd=%d not accepted\n",
                           w->id, new_fd);
                    close(new_fd);
                }
            }
        }

        for (int i = 0; i < w->num_clients; i++)
        {
            if (!FD_ISSET(w->clients[i], &readfds))
                continue;

            handle_http_request(w->clients[i], w->cfg);

            close(w->clients[i]);
            w->clients[i] = w->clients[w->num_clients - 1];
            w->num_clients--;
            i--;
        }
    }

    return NULL;
}
