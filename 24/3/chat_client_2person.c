#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define SERVER_IP "127.0.0.1"
#define PORT 5001
#define BUFFER_SIZE 4096

int socket_fd;

void *receive_messages(void *arg) {
    char buffer[BUFFER_SIZE];
    int recv_len;
    
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        recv_len = recv(socket_fd, buffer, BUFFER_SIZE - 1, 0);
        
        if (recv_len <= 0) {
            printf("Connection closed\n");
            break;
        }
        
        printf("\nPartner: %s", buffer);
        printf("You: ");
        fflush(stdout);
    }
    
    close(socket_fd);
    exit(0);
}

int main() {
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    pthread_t thread_id;
    
    // Create socket
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        perror("socket");
        exit(1);
    }
    
    // Connect to server
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
    
    if (connect(socket_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        exit(1);
    }
    
    printf("Connected to server %s:%d\n", SERVER_IP, PORT);
    printf("Waiting for a partner to chat...\n");
    
    // Create thread to receive messages
    pthread_create(&thread_id, NULL, receive_messages, NULL);
    pthread_detach(thread_id);
    
    // Send messages
    printf("You: ");
    while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        if (send(socket_fd, buffer, strlen(buffer), 0) < 0) {
            perror("send");
            break;
        }
        printf("You: ");
    }
    
    close(socket_fd);
    return 0;
}
