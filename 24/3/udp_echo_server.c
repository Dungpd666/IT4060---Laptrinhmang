#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 2048

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Su dung: %s <Port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    if (port <= 0 || port > 65535) {
        printf("Port khong hop le\n");
        return 1;
    }

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        perror("Loi tao socket");
        return 1;
    }

    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons((unsigned short)port);

    if (bind(s, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Loi bind");
        close(s);
        return 1;
    }

    printf("UDP echo server dang lang nghe tai cong %d...\n", port);

    while (1) {
        char buf[BUF_SIZE];
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);

        ssize_t n = recvfrom(s, buf, sizeof(buf) - 1, 0,
                             (struct sockaddr *)&cli_addr, &cli_len);
        if (n < 0) {
            perror("Loi recvfrom");
            continue;
        }

        buf[n] = '\0';
        printf("Nhan tu %s:%d -> %s\n",
               inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port), buf);

        if (sendto(s, buf, (size_t)n, 0, (struct sockaddr *)&cli_addr, cli_len) < 0) {
            perror("Loi sendto");
        }
    }

    close(s);
    return 0;
}
