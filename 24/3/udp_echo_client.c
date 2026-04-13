#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 2048

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Su dung: %s <ServerIP> <Port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[2]);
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
    serv_addr.sin_port = htons((unsigned short)port);

    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) <= 0) {
        perror("IP khong hop le");
        close(s);
        return 1;
    }

    printf("Nhap du lieu de gui (go exit de thoat):\n");

    while (1) {
        char send_buf[BUF_SIZE];
        char recv_buf[BUF_SIZE];

        if (fgets(send_buf, sizeof(send_buf), stdin) == NULL) {
            break;
        }

        size_t len = strlen(send_buf);
        if (len > 0 && send_buf[len - 1] == '\n') {
            send_buf[len - 1] = '\0';
            len--;
        }

        if (strcmp(send_buf, "exit") == 0) {
            break;
        }

        if (sendto(s, send_buf, len, 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("Loi sendto");
            continue;
        }

        ssize_t n = recvfrom(s, recv_buf, sizeof(recv_buf) - 1, 0, NULL, NULL);
        if (n < 0) {
            perror("Loi recvfrom");
            continue;
        }

        recv_buf[n] = '\0';
        printf("Echo tu server: %s\n", recv_buf);
    }

    close(s);
    return 0;
}
