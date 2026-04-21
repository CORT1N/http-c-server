#include <arpa/inet.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "config.h"
#include "http.h"

const char *get_mime_type(const char *path)
{
    const char *ext = strrchr(path, '.');
    if (!ext)
        return "text/html";

    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0)
        return "text/html";
    if (strcmp(ext, ".png") == 0)
        return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0)
        return "image/jpeg";

    return "text/html";
}

void send_404(int client_fd)
{
    const char *body = "<html><body><h1>404 Not Found</h1></body></html>";

    char header[256];
    int header_len = snprintf(header, sizeof(header),
                              "HTTP/1.1 404 Not Found\r\n"
                              "Content-Type: text/html\r\n"
                              "Content-Length: %zu\r\n"
                              "Connection: close\r\n"
                              "\r\n",
                              strlen(body));

    send(client_fd, header, header_len, 0);
    send(client_fd, body, strlen(body), 0);
}

void serve_file(int client_fd, const char *url_path, const server_config_t *cfg)
{
    char path[PATH_MAX];
    char buffer[BUFFER_SIZE];

    if (strcmp(url_path, "/") == 0)
        snprintf(path, sizeof(path), "%s/index.html", cfg->www_root);
    else
        snprintf(path, sizeof(path), "%s%s", cfg->www_root, url_path);

    int file_fd = open(path, O_RDONLY);
    if (file_fd < 0)
    {
        send_404(client_fd);
        return;
    }

    struct stat st;
    if (fstat(file_fd, &st) < 0)
    {
        close(file_fd);
        send_404(client_fd);
        return;
    }

    const char *mime_type = get_mime_type(path);

    char header[512];
    int header_len = snprintf(header, sizeof(header),
                              "HTTP/1.1 200 OK\r\n"
                              "Content-Type: %s\r\n"
                              "Content-Length: %lld\r\n"
                              "Connection: close\r\n"
                              "\r\n",
                              mime_type, (long long)st.st_size);

    send(client_fd, header, header_len, 0);

    ssize_t n;
    while ((n = read(file_fd, buffer, sizeof(buffer))) > 0)
        send(client_fd, buffer, n, 0);

    close(file_fd);
}

void handle_http_request(int client_fd, const server_config_t *cfg)
{
    char buffer[BUFFER_SIZE];
    char method[16];
    char url_path[512];

    ssize_t n = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (n <= 0)
        return;

    buffer[n] = '\0';

    if (sscanf(buffer, "%15s %511s", method, url_path) != 2)
    {
        send_404(client_fd);
        return;
    }

    if (strcmp(method, "GET") != 0)
    {
        send_404(client_fd);
        return;
    }

    serve_file(client_fd, url_path, cfg);
}
