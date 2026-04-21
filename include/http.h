#ifndef HTTP_H
#define HTTP_H

#include "config.h"

const char *get_mime_type(const char *path);
void send_404(int client_fd);
void serve_file(int client_fd, const char *url_path, const server_config_t *cfg);
void handle_http_request(int client_fd, const server_config_t *cfg);

#endif
