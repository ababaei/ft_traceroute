#include "ft_traceroute.h"

// This is the main logic file, here the trace probe will be sent and will wait
// for a response for a given duration

int trace_loop(t_trace_stats *trace_infos) {
    struct sockaddr_in dest, from;
    // int raw_icmp, sock_udp;
    int datasize;
    int current_ttl = 1;
    // char payload[PAYLOAD_SIZE]; // this is the data of our message
    char recvbuf[1024];
    char buffer[64] = {0};
    fd_set readfds;
    int retval = 0;
    socklen_t fromlen = sizeof(from);
    t_probe probes_list[3]; //this will be used to fill everything needed for each probe (ip, code, rtt)
    // char ip_addr[INET_ADDRSTRLEN];

    struct timeval send_time[3];
    struct timeval rec_time[3];

    struct timeval tv;
    tv.tv_sec = 3;
    tv.tv_usec = 0;

    // Creating a raw socket for IPV4 and ICMP protocol
    if ((trace_infos->icmp_sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP)) == -1) {
        fprintf(stderr, "Socket creation failed with error: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    //creating a raw socket for IPV4 and UDP protocol
    if ((trace_infos->udp_sock = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        fprintf(stderr, "Socket creation failed with error: %s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    if (resolve_hostname(trace_infos->hostname, trace_infos->ip_addr)) {
        fprintf(stderr, "%s: Name or service not known\n", trace_infos->hostname);
        return(-1);
    }

    // converting address from text to binary so it can be used with sendto()
    if (inet_pton(AF_INET, trace_infos->ip_addr, &dest.sin_addr) <= 0) {
        fprintf(stderr, "Invalid address / address not supported\n");
        return(-1);
    }

    display_transmit(trace_infos);

    dest.sin_family = AF_INET;
    datasize = PAYLOAD_SIZE;
    // int timeout = 0;

    while (current_ttl <= trace_infos->max_hops && g_running) {
        FD_ZERO(&readfds);
        FD_SET(trace_infos->icmp_sock, &readfds);
        memset(probes_list, 0, sizeof(t_probe) * 3);
        // timeout = 0;

        if (setsockopt(trace_infos->udp_sock, IPPROTO_IP, IP_TTL, &current_ttl, sizeof(current_ttl)) < 0) {
            fprintf(stderr, "Error setting TTL: %s\n", strerror(errno));
            return(-1);
        }

        for (int i = 0; i < 3; i++) {
            dest.sin_port = htons(PORT + (current_ttl - 1) * 3 + i);
            sendto(trace_infos->udp_sock, buffer, datasize, 0, (struct sockaddr *)&dest, sizeof(dest));
            gettimeofday(&send_time[i], NULL);
            //here maybe store send timestamp for each packets
            if ((retval = select(trace_infos->icmp_sock + 1, &readfds, NULL, NULL, &tv)) == -1)
            {
                fprintf(stderr, "Error on function select(): %s\n", strerror(errno));
                return(-1); //not sure about this return
            }
            else if (retval)
            {
                //recv and parsing
                //need to use FD_ISSET
                if (FD_ISSET(trace_infos->icmp_sock, &readfds))
                {
                    // printf("TEST IF RETVAL\n");
                    if ((trace_infos->recv_size = recvfrom(trace_infos->icmp_sock, recvbuf, sizeof(recvbuf), 0, (struct sockaddr *)&from, &fromlen)) == -1) {
                        fprintf(stderr, "Error receiving on raw socket with error: %s\n", strerror(errno));
                        return (-1);
                    } else if (trace_infos->recv_size > 0) {
                        gettimeofday(&rec_time[i], NULL); //you can't assume the position of probes coming back
                        parse_reply(recvbuf, trace_infos, probes_list);
                    }
                }
            }
            else
            {
                printf("TIMEOUT\n");
                //timeout
            }
        }

        trace_infos->current_ttl = current_ttl;
        //display_received(trace_infos, timeout);
        current_ttl++;
    }
    return (1);
}
