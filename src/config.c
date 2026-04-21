#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"

static void trim(char *s)
{
    char *start = s;
    while (*start && isspace((unsigned char)*start))
        start++;

    if (start != s)
        memmove(s, start, strlen(start) + 1);

    char *end = s + strlen(s) - 1;
    while (end >= s && isspace((unsigned char)*end))
    {
        *end = '\0';
        end--;
    }
}

void config_init(server_config_t *cfg)
{
    cfg->port = DEFAULT_PORT;
    strncpy(cfg->www_root, DEFAULT_WWW_ROOT, sizeof(cfg->www_root) - 1);
    cfg->www_root[sizeof(cfg->www_root) - 1] = '\0';
    cfg->num_workers = DEFAULT_NUM_WORKERS;
    cfg->clients_per_worker = DEFAULT_CLIENTS_PER_WORKER;
}

int config_load(server_config_t *cfg, const char *filename)
{
    FILE *f = fopen(filename, "r");
    if (!f)
        return -1;

    char line[1024];

    while (fgets(line, sizeof(line), f))
    {
        trim(line);

        if (line[0] == '\0' || line[0] == '#')
            continue;

        char *eq = strchr(line, '=');
        if (!eq)
            continue;

        *eq = '\0';
        char *key = line;
        char *value = eq + 1;

        trim(key);
        trim(value);

        if (strcmp(key, "port") == 0)
            cfg->port = atoi(value);
        else if (strcmp(key, "www_root") == 0)
        {
            strncpy(cfg->www_root, value, sizeof(cfg->www_root) - 1);
            cfg->www_root[sizeof(cfg->www_root) - 1] = '\0';
        }
        else if (strcmp(key, "num_workers") == 0)
            cfg->num_workers = atoi(value);
        else if (strcmp(key, "clients_per_worker") == 0)
            cfg->clients_per_worker = atoi(value);
    }

    fclose(f);
    return 0;
}
