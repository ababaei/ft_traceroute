#include "ft_traceroute.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netinet/udp.h>
#include <string.h>

void parse_reply(char *buf, t_trace_stats *trace_infos, t_probe *probes_list) {
    struct icmphdr *icmp_ptr;
    struct iphdr *ip = (struct iphdr *)buf;
    struct udphdr *udp_ptr;
    struct iphdr *inner_iphdr;
    unsigned short from_port;
    int i;

    struct timeval tmp_end_time;
    gettimeofday(&tmp_end_time, NULL);

    //This section is needed because of variable sized header, IP header with options may vary in size.
    // So it need to be check with its real size before being cast and read.
    if (trace_infos->recv_size < (int)(sizeof(struct iphdr) + sizeof(struct icmphdr)))
        return;
    if (ip->ihl * 4 < (int)sizeof(struct iphdr))
        return;
    if (trace_infos->recv_size < (int)(ip->ihl  * 4 + sizeof(struct iphdr) + sizeof(struct icmphdr) + sizeof(struct udphdr)))
        return;
    icmp_ptr = (struct icmphdr *)(buf + (ip->ihl * 4));
    inner_iphdr = (struct iphdr *)(buf + (ip->ihl * 4) + sizeof(*icmp_ptr));
    if (inner_iphdr->ihl * 4 < (int)sizeof(struct iphdr))
        return;
    if (trace_infos->recv_size < (int)(ip->ihl  * 4 + inner_iphdr->ihl * 4 + sizeof(struct icmphdr) + sizeof(struct udphdr)))
        return;
    if (inner_iphdr->protocol != IPPROTO_UDP)
        return;
    udp_ptr = (struct udphdr *)(buf + (ip->ihl * 4) + sizeof(*icmp_ptr) + (inner_iphdr->ihl * 4));

    inet_ntop(AF_INET, &ip->saddr, trace_infos->from_ip, INET_ADDRSTRLEN);
    from_port = ntohs(udp_ptr->uh_dport);

    if (from_port < PORT + trace_infos->max_hops * 3 &&
        from_port >= PORT)
        i = (from_port - PORT) % 3;
    else
        return;

    // printf("%s ", trace_infos->from_ip);// this is just a test and need to be put elsewhere, not in parsing
    // printf("PORT=%d\n", (ntohs(from_port) - PORT) % 3);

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
        return;

    probes_list[i].end_time = tmp_end_time;
    // printf("START:%p\n",probes_list[i]->start_time);
    // printf("END:%p\n",probes_list[i].end_time);
    probes_list[i].rtt = time_diff(&(probes_list[i].start_time), &(probes_list[i].end_time));
    probes_list[i].code = trace_infos->icmp_code;
    strlcpy(probes_list[i].from_ip, trace_infos->from_ip, INET_ADDRSTRLEN);
}
