#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define MAX_CLIENTS 100

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_sockets[MAX_CLIENTS];
    int client_count = 0;
    
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_sockets[i] = 0;
    }
    
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(8080);
    
    bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_socket, 10);
    
    fd_set readfds;
    int max_sd, sd, activity;
    char buffer[1024];
    
    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_socket, &readfds);
        max_sd = server_socket;
        
        for (int i = 0; i < MAX_CLIENTS; i++) {
            sd = client_sockets[i];
            if (sd > 0) {
                FD_SET(sd, &readfds);
            }
            if (sd > max_sd) {
                max_sd = sd;
            }
        }
        
        activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);
        
        if (FD_ISSET(server_socket, &readfds)) {
            client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
            
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = client_socket;
                    client_count++;
                    
                    sprintf(buffer, "Xin chào. Hiện có %d clients đang kết nối.\n", client_count);
                    send(client_socket, buffer, strlen(buffer), 0);
                    break;
                }
            }
        }
        
        for (int i = 0; i < MAX_CLIENTS; i++) {
            sd = client_sockets[i];
            
            if (FD_ISSET(sd, &readfds)) {
                int bytes_received = recv(sd, buffer, sizeof(buffer) - 1, 0);
                
                if (bytes_received <= 0) {
                    close(sd);
                    client_sockets[i] = 0;
                    client_count--;
                } else {
                    buffer[bytes_received] = '\0';
                    
                    if (strncmp(buffer, "exit", 4) == 0) {
                        char *bye = "Tạm biệt\n";
                        send(sd, bye, strlen(bye), 0);
                        close(sd);
                        client_sockets[i] = 0;
                        client_count--;
                    } else {
                        for (int j = 0; j < bytes_received; j++) {
                            if (isalpha(buffer[j])) {
                                if (buffer[j] == 'Z') {
                                    buffer[j] = 'A';
                                } else if (buffer[j] == 'z') {
                                    buffer[j] = 'a';
                                } else {
                                    buffer[j] = buffer[j] + 1;
                                }
                            } else if (isdigit(buffer[j])) {
                                buffer[j] = '9' - (buffer[j] - '0');
                            }
                        }
                        send(sd, buffer, bytes_received, 0);
                    }
                }
            }
        }
    }
    
    close(server_socket);
    return 0;
}
