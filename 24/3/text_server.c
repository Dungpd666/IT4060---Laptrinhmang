#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8888
#define RECV_SIZE 64
#define PATTERN "0123456789"

static int count_pattern(const char *text, size_t n, const char *pattern, size_t m) {
    int count = 0;
    if (n < m) {
        return 0;
    }

    for (size_t i = 0; i + m <= n; i++) {
        if (memcmp(text + i, pattern, m) == 0) {
            count++;
        }
    }

    return count;
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Loi bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 3) < 0) {
        perror("Loi listen");
        close(server_fd);
        return 1;
    }

    printf("Server dang cho ket noi...\n");
    new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
    if (new_socket < 0) {
        perror("Loi accept");
        close(server_fd);
        return 1;
    }

    const char *pattern = PATTERN;
    const size_t pattern_len = strlen(pattern);
    char recv_buf[RECV_SIZE];
    char tail[16] = {0};
    size_t tail_len = 0;
    long long total = 0;

    while (1) {
        ssize_t n = recv(new_socket, recv_buf, sizeof(recv_buf), 0);
        if (n < 0) {
            perror("Loi recv");
            break;
        }
        if (n == 0) {
            printf("Client da dong ket noi.\n");
            break;
        }

        size_t combined_len = tail_len + (size_t)n;
        char combined[RECV_SIZE + 16];

        memcpy(combined, tail, tail_len);
        memcpy(combined + tail_len, recv_buf, (size_t)n);

        total += count_pattern(combined, combined_len, pattern, pattern_len);

        if (combined_len >= pattern_len - 1) {
            tail_len = pattern_len - 1;
            memcpy(tail, combined + combined_len - tail_len, tail_len);
        } else {
            tail_len = combined_len;
            memcpy(tail, combined, tail_len);
        }

        printf("Tong so lan xuat hien '%s' den hien tai: %lld\n", pattern, total);
    }

    close(new_socket);
    close(server_fd);
    return 0;
}
