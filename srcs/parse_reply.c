#include "ft_traceroute.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/udp.h>
#include <string.h>

void parse_reply(char *buf, t_trace_stats *trace_infos, t_probe *probes_list) {
    struct icmphdr *icmp_ptr;
    struct iphdr *ip = (struct iphdr *)buf;
    struct udphdr *udp_ptr;
    struct iphdr *inner_iphdr;
    int i = 0;

    struct timeval tmp_end_time;
    gettimeofday(&tmp_end_time, NULL);

    icmp_ptr = (struct icmphdr *)(buf + (ip->ihl * 4));
    inner_iphdr = (struct iphdr *)(buf + (ip->ihl * 4) + sizeof(*icmp_ptr)); //need to check that if its working
    udp_ptr = (struct udphdr *)(buf + (ip->ihl * 4) + sizeof(*icmp_ptr) + (inner_iphdr->ihl * 4));

    inet_ntop(AF_INET, &ip->saddr, trace_infos->from_ip, INET_ADDRSTRLEN);
    i = (ntohs(udp_ptr->uh_dport) - PORT) % 3;

    printf("%s ", trace_infos->from_ip);// this is just a test and need to be put elsewhere, not in parsing
    printf("PORT=%d\n", (ntohs(udp_ptr->uh_dport) - PORT) % 3);

    if (trace_infos->recv_size == 0)
        printf("ERROR\n");

    trace_infos->icmp_type = icmp_ptr->type;
    trace_infos->icmp_code = icmp_ptr->code;

    if (trace_infos->icmp_type == ICMP_DEST_UNREACH && trace_infos->icmp_code == ICMP_PORT_UNREACH)
        g_running = false;
    else if (trace_infos->icmp_type == ICMP_DEST_UNREACH && trace_infos->icmp_code != ICMP_PORT_UNREACH)
    {
        probes_list[i].code = trace_infos->icmp_code;
        g_running = false;
    }
    else if (trace_infos->icmp_type != ICMP_TIME_EXCEEDED)
    {
        return;
    }
    probes_list[i].end_time = &tmp_end_time;
    probes_list[i].code = trace_infos->icmp_code;
    strlcpy(probes_list[i].ip_addr, trace_infos->from_ip, INET_ADDRSTRLEN);
}
