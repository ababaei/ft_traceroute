#include "ft_traceroute.h"

void display_transmit(t_trace_stats *trace_infos)
{
    printf("traceroute to %s (%s), %d hops max, %d byte packets",
           trace_infos->hostname,
           trace_infos->ip_addr,
           trace_infos->max_hops,
           PAYLOAD_SIZE + (int)(sizeof(struct iphdr) + sizeof(struct udphdr)));
    printf("\n");
}

void display_received(t_trace_stats *trace_infos, t_probe *probes_list)
{
    char last_ip[INET_ADDRSTRLEN];
    char error_codes[17] = {"NHP*FS*******XVC"};

    printf("%2d  ", trace_infos->current_ttl);
    if (probes_list[0].from_ip[0] != 0)
        printf("%s (%s)  ", trace_infos->from_ip, trace_infos->from_ip);
    strlcpy(last_ip, trace_infos->from_ip, INET_ADDRSTRLEN);

    for (int i = 0; i < 3; i++) {
        if (probes_list[i].from_ip[0] == 0)
            printf("*  ");
        else
        {
            if (strcmp(last_ip, probes_list[i].from_ip))
            {
                printf("%s (%s)  ", probes_list[i].from_ip, probes_list[i].from_ip);
                strlcpy(last_ip, probes_list[i].from_ip, INET_ADDRSTRLEN);
            }
            printf("%.3f ms ", probes_list[i].rtt);

            if (trace_infos->icmp_type == 3 && probes_list[i].code != 3)
                printf("!%c  ", error_codes[probes_list[i].code]);
        }
    }
    printf("\n");
}
