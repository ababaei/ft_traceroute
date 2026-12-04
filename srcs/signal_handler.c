#include "ft_traceroute.h"

//This is used so we can quit cleanly on CTRL+C
// gptr_trace_infos is declared inside the main function
void handle_sigint(int signum)
{
    (void)signum;
    g_running = false;
    close(gptr_trace_infos->icmp_sock);
    close(gptr_trace_infos->udp_sock);
    free(gptr_trace_infos->hostname);

    exit(0);
}
