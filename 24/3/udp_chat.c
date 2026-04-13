#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define BUF_SIZE 1024

static int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        return -1;
    }
    return 0;
}

int main(int argc, char **argv) {
    int sockfd;
    int port_s;
    int port_d;
    const char *ip_d;
    struct sockaddr_in local_addr;
    struct sockaddr_in peer_addr;

    if (argc != 4) {
        fprintf(stderr, "Cach dung: %s port_s ip_d port_d\n", argv[0]);
        return 1;
    }

    port_s = atoi(argv[1]);
    ip_d = argv[2];
    port_d = atoi(argv[3]);

    if (port_s <= 0 || port_s > 65535 || port_d <= 0 || port_d > 65535) {
        fprintf(stderr, "Port khong hop le\n");
        return 1;
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    memset(&local_addr, 0, sizeof(local_addr));
    local_addr.sin_family = AF_INET;
    local_addr.sin_port = htons((unsigned short)port_s);
    local_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sockfd, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0) {
        perror("bind");
        close(sockfd);
        return 1;
    }

    memset(&peer_addr, 0, sizeof(peer_addr));
    peer_addr.sin_family = AF_INET;
    peer_addr.sin_port = htons((unsigned short)port_d);

    if (inet_pton(AF_INET, ip_d, &peer_addr.sin_addr) <= 0) {
        fprintf(stderr, "Dia chi IP dich khong hop le\n");
        close(sockfd);
        return 1;
    }

    if (set_nonblocking(sockfd) < 0) {
        perror("fcntl socket");
        close(sockfd);
        return 1;
    }

    if (set_nonblocking(STDIN_FILENO) < 0) {
        perror("fcntl stdin");
        close(sockfd);
        return 1;
    }

    while (1) {
        fd_set read_fds;
        int max_fd = sockfd > STDIN_FILENO ? sockfd : STDIN_FILENO;
        struct timeval tv;

        FD_ZERO(&read_fds);
        FD_SET(sockfd, &read_fds);
        FD_SET(STDIN_FILENO, &read_fds);

        tv.tv_sec = 0;
        tv.tv_usec = 200000;

        if (select(max_fd + 1, &read_fds, NULL, NULL, &tv) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("select");
            break;
        }

        if (FD_ISSET(sockfd, &read_fds)) {
            for (;;) {
                char recv_buf[BUF_SIZE];
                struct sockaddr_in from_addr;
                socklen_t from_len = sizeof(from_addr);
                ssize_t n = recvfrom(sockfd, recv_buf, sizeof(recv_buf) - 1, 0,
                                     (struct sockaddr *)&from_addr, &from_len);

                if (n > 0) {
                    char ip_buf[INET_ADDRSTRLEN];
                    recv_buf[n] = '\0';
                    inet_ntop(AF_INET, &from_addr.sin_addr, ip_buf, sizeof(ip_buf));
                    printf("\n[%s:%d] %s", ip_buf, ntohs(from_addr.sin_port), recv_buf);
                    if (recv_buf[n - 1] != '\n') {
                        printf("\n");
                    }
                    fflush(stdout);
                    continue;
                }

                if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                    break;
                }

                if (n < 0) {
                    perror("recvfrom");
                }
                break;
            }
        }

        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            char send_buf[BUF_SIZE];
            ssize_t n = read(STDIN_FILENO, send_buf, sizeof(send_buf) - 1);
            if (n > 0) {
                send_buf[n] = '\0';

                if (strncmp(send_buf, "/quit", 5) == 0) {
                    break;
                }

                ssize_t sent = sendto(sockfd, send_buf, strlen(send_buf), 0,
                                      (struct sockaddr *)&peer_addr, sizeof(peer_addr));
                if (sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                    perror("sendto");
                }
            }
        }
    }

    close(sockfd);
    return 0;
}
