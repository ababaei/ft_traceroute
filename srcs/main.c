#include "ft_traceroute.h"
#include <stdio.h>
#include <stdlib.h>

int g_running = 1;
t_trace_stats *gptr_trace_infos = NULL;

void init_infos(t_trace_stats *trace_infos)
{
    memset(trace_infos->ip_addr, 0, INET_ADDRSTRLEN);
    trace_infos->recv_size = 0;
    trace_infos->ttl = 1;
    trace_infos->max_hops = 30;
}

int main(int argc, char **argv)
{
    int opt;
    t_trace_stats trace_infos;
    gptr_trace_infos = &trace_infos;
    int ret;

    static struct option long_options[] =
    {
        {"help", optional_argument, NULL, 'h'},
        {NULL, 0, NULL, 0}
    };

    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <hostname>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    signal(SIGINT, handle_sigint);

    while ((opt = getopt_long(argc, argv, "h", long_options, NULL)) != -1)
    {
        switch (opt)
        {
            case 'h':
                fprintf(stderr, "Usage: %s <hostname>\n", argv[0]);
                exit(EXIT_FAILURE);
            case '?':
                exit(EXIT_FAILURE);
        }
    }

    init_infos(&trace_infos);
    gptr_trace_infos = &trace_infos;
    if ((trace_infos.hostname = strdup(argv[optind])) == NULL)
    {
        fprintf(stderr, "Error copying hostname: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    if ((ret = trace_loop(&trace_infos)) == -1)
    {
        close(trace_infos.udp_sock);
        close(trace_infos.icmp_sock);
        exit(EXIT_FAILURE);
    }

    close(trace_infos.udp_sock);
    close(trace_infos.icmp_sock);
    return (ret);
}
