#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/select.h>
#include <fcntl.h>

#define MAX_BUFFER 1024

int main(int argc, char *argv[]) {
    if (argc < 4) {
        return 1;
    }

    int local_port = atoi(argv[1]);
    char *remote_ip = argv[2];
    int remote_port = atoi(argv[3]);
    
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == -1) {
        perror("socket() failed");
        return 1;
    }

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in my_addr = {0};
    my_addr.sin_family = AF_INET;
    my_addr.sin_addr.s_addr = INADDR_ANY;
    my_addr.sin_port = htons(local_port);

    if (bind(sock, (struct sockaddr *)&my_addr, sizeof(my_addr))) {
        perror("bind() failed");
        close(sock);
        return 1;
    }

    struct sockaddr_in remote_addr = {0};
    remote_addr.sin_family = AF_INET;
    remote_addr.sin_port = htons(remote_port);
    if (inet_pton(AF_INET, remote_ip, &remote_addr.sin_addr) <= 0) {
        perror("Invalid IP");
        close(sock);
        return 1;
    }

    fd_set readfds;
    struct timeval tv;
    char buffer[MAX_BUFFER];
    struct sockaddr_in addr;
    socklen_t addr_len = sizeof(addr);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);  
        FD_SET(sock, &readfds);           

        tv.tv_sec = 5;
        tv.tv_usec = 0;

        int activity = select(sock + 1, &readfds, NULL, NULL, &tv);

        if (activity < 0) {
            perror("select() failed");
            break;
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                buffer[strcspn(buffer, "\n")] = 0;

                if (strcmp(buffer, "exit") == 0) {
                    printf("Goodbye!\n");
                    break;
                }

                if (sendto(sock, buffer, strlen(buffer), 0, 
                          (struct sockaddr *)&remote_addr, sizeof(remote_addr)) == -1) {
                    perror("sendto() failed");
                } else {
                    printf("[You]: %s\n", buffer);
                }
            }
        }

        if (FD_ISSET(sock, &readfds)) {
            int recv_len = recvfrom(sock, buffer, sizeof(buffer) - 1, 0, 
                                   (struct sockaddr *)&addr, &addr_len);
            if (recv_len > 0) {
                buffer[recv_len] = '\0';
                printf("[%s:%u]: %s\n", inet_ntoa(addr.sin_addr), 
                       ntohs(addr.sin_port), buffer);
            }
        }
    }

    close(sock);
    return 0;
}
