#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/select.h>
#include <ctype.h>

int main() {
    int server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == -1) {
        perror("socket() failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    if (bind(server, (struct sockaddr *)&addr, sizeof(addr))) {
        perror("bind() failed");
        close(server);
        return 1;
    }

    if (listen(server, 10)) {
        perror("listen() failed");
        close(server);
        return 1;
    }

    int clients[100] = {0};
    int client_count = 0;
    
    fd_set fdread;
    struct timeval tv;
    char buf[256];

    while (1) {
        FD_ZERO(&fdread);
        FD_SET(server, &fdread);
        int max_fd = server;

        for (int i = 0; i < 100; i++) {
            if (clients[i] > 0) {
                FD_SET(clients[i], &fdread);
                if (clients[i] > max_fd) {
                    max_fd = clients[i];
                }
            }
        }

        tv.tv_sec = 5;
        tv.tv_usec = 0;

        int ret = select(max_fd + 1, &fdread, NULL, NULL, &tv);
        if (ret < 0) {
            perror("select() failed");
            break;
        }

        if (ret == 0) {
            continue;
        }

        if (FD_ISSET(server, &fdread)) {
            int client = accept(server, NULL, NULL);
            for (int i = 0; i < 100; i++) {
                if (clients[i] == 0) {
                    clients[i] = client;
                    client_count++;
                    sprintf(buf, "Xin chào. Hiện có %d clients đang kết nối.\n", client_count);
                    send(client, buf, strlen(buf), 0);
                    break;
                }
            }
        }

        for (int i = 0; i < 100; i++) {
            int c_fd = clients[i];
            if (c_fd > 0 && FD_ISSET(c_fd, &fdread)) {
                ret = recv(c_fd, buf, sizeof(buf) - 1, 0);
                if (ret <= 0) {
                    close(c_fd);
                    clients[i] = 0;
                    client_count--;
                } else {
                    buf[ret] = 0;
                    if (strncmp(buf, "exit", 4) == 0) {
                        send(c_fd, "Tạm biệt\n", 10, 0);
                        close(c_fd);
                        clients[i] = 0;
                        client_count--;
                    } else {
                        for (int j = 0; j < ret; j++) {
                            if (isalpha(buf[j])) {
                                if (buf[j] == 'Z') buf[j] = 'A';
                                else if (buf[j] == 'z') buf[j] = 'a';
                                else buf[j]++;
                            } else if (isdigit(buf[j])) {
                                buf[j] = '9' - (buf[j] - '0');
                            }
                        }
                        send(c_fd, buf, ret, 0);
                    }
                }
            }
        }
    }

    close(server);
    return 0;
}