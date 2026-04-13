#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define BUF_SIZE 1024

static void trim_crlf(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

int main(int argc, char **argv) {
    const char *server_ip = "127.0.0.1";
    int port = 9090;
    int sockfd;
    struct sockaddr_in server_addr;
    char recv_buf[BUF_SIZE];
    char send_buf[BUF_SIZE];

    if (argc >= 2) {
        server_ip = argv[1];
    }
    if (argc >= 3) {
        port = atoi(argv[2]);
    }

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((unsigned short)port);

    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "Dia chi IP khong hop le\n");
        close(sockfd);
        return 1;
    }

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(sockfd);
        return 1;
    }

    while (1) {
        ssize_t n = recv(sockfd, recv_buf, sizeof(recv_buf) - 1, 0);
        if (n <= 0) {
            break;
        }
        recv_buf[n] = '\0';
        printf("%s", recv_buf);

        if (!strstr(recv_buf, "Nhap ho ten") && !strstr(recv_buf, "Nhap MSSV")) {
            continue;
        }

        if (fgets(send_buf, sizeof(send_buf), stdin) == NULL) {
            break;
        }
        trim_crlf(send_buf);
        strcat(send_buf, "\n");
        send(sockfd, send_buf, strlen(send_buf), 0);
    }

    close(sockfd);
    return 0;
}
