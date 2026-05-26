#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <sys/types.h>

#define PORT 5001
#define BUFFER_SIZE 4096
#define MAX_QUEUE 10

typedef struct {
    int socket_fd;
    int id;
    int pair_id;
} Client;

// Queue to hold waiting clients
Client *waiting_queue[MAX_QUEUE];
int queue_count = 0;
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;

void *handle_client(void *arg) {
    Client *client = (Client *)arg;
    Client *pair = NULL;
    char buffer[BUFFER_SIZE];
    int recv_len;
    
    printf("Client %d connected\n", client->id);
    
    // Add client to queue
    pthread_mutex_lock(&queue_mutex);
    if (queue_count < MAX_QUEUE) {
        waiting_queue[queue_count] = client;
        queue_count++;
        
        // Check if we have a pair
        if (queue_count >= 2) {
            pair = waiting_queue[0];
            client->pair_id = pair->id;
            pair->pair_id = client->id;
            
            // Remove paired client from queue
            for (int i = 0; i < queue_count - 1; i++) {
                waiting_queue[i] = waiting_queue[i + 1];
            }
            queue_count--;
            
            printf("Pairing client %d with client %d\n", client->id, pair->id);
        }
    }
    pthread_mutex_unlock(&queue_mutex);
    
    // If paired, start chat
    if (pair != NULL) {
        // Exchange messages between the two clients
        while (1) {
            // Receive from current client
            memset(buffer, 0, BUFFER_SIZE);
            recv_len = recv(client->socket_fd, buffer, BUFFER_SIZE - 1, 0);
            
            if (recv_len <= 0) {
                printf("Client %d disconnected\n", client->id);
                break;
            }
            
            // Send to paired client
            if (send(pair->socket_fd, buffer, recv_len, 0) < 0) {
                printf("Failed to send message to client %d\n", pair->id);
                break;
            }
            
            printf("Message from client %d to client %d: %s", client->id, pair->id, buffer);
        }
        
        // Notify paired client
        sprintf(buffer, "Chat partner disconnected\n");
        send(pair->socket_fd, buffer, strlen(buffer), 0);
    }
    
    close(client->socket_fd);
    free(client);
    
    return NULL;
}

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len;
    pthread_t thread_id;
    int client_counter = 0;
    
    // Create socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("socket");
        exit(1);
    }
    
    // Allow reusing the address
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // Bind socket
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }
    
    // Listen
    if (listen(server_socket, 5) < 0) {
        perror("listen");
        exit(1);
    }
    
    printf("Chat server listening on port %d\n", PORT);
    printf("Waiting for clients to connect...\n");
    
    while (1) {
        client_addr_len = sizeof(client_addr);
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_len);
        
        if (client_socket < 0) {
            perror("accept");
            continue;
        }
        
        // Create client structure
        Client *new_client = malloc(sizeof(Client));
        new_client->socket_fd = client_socket;
        new_client->id = ++client_counter;
        new_client->pair_id = -1;
        
        // Create thread to handle client
        pthread_create(&thread_id, NULL, handle_client, (void *)new_client);
        pthread_detach(thread_id);
    }
    
    close(server_socket);
    return 0;
}
