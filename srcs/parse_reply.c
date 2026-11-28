#include "ft_trace.h"
#include <arpa/inet.h>
#include <bits/types/struct_timeval.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <netinet/udp.h>
#include <stdio.h>
#include <sys/socket.h>

void parse_reply(char *buf, t_trace_stats *trace_infos, t_probe *probes_list) {
    struct icmphdr *icmp_ptr;
    struct iphdr *ip = (struct iphdr *)buf;
    struct udphdr *udp_ptr;
    int i;

    struct timeval *tmp_end_time;
    gettimeofday(tmp_end_time, NULL);

    icmp_ptr = (struct icmphdr *)(buf + (ip->ihl * 4));
    udp_ptr = (struct udphdr *)(buf + (ip->ihl * 4)); //need to check that if its working

    inet_ntop(AF_INET, &ip->saddr, trace_infos->from_ip, INET_ADDRSTRLEN);
    //printf("%s", source); this is just a test and need to be put elsewhere, not in parsing

    if (trace_infos->recv_size == 0)
        printf("ERROR\n");

    trace_infos->icmp_type = icmp_ptr->type;
    trace_infos->icmp_code = icmp_ptr->code;

    if (trace_infos->icmp_type == ICMP_DEST_UNREACH && trace_infos->icmp_code == ICMP_PORT_UNREACH)
        g_running = false;
    else if (trace_infos->icmp_type == ICMP_DEST_UNREACH && trace_infos->icmp_code == ICMP_PORT_UNREACH)
    {
        probes_list[i].code = trace_infos->icmp_code;
        g_running = false;
    }
    else if (trace_infos->icmp_type != ICMP_TIME_EXCEEDED)
        return;

    // if (trace_infos->icmp_type == ECHO_REPLY)
    //   handle_echo_reply(trace_infos);
    if (trace_infos->icmp_type == TTL_EXCEED)
        handle_ttl_exceeded(trace_infos);
    if (trace_infos->icmp_type == DEST_UNREACH)
        handle_dest_unreach(trace_infos);
}
