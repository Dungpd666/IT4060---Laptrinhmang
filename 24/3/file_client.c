#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define SERVER_IP "127.0.0.1"
#define PORT 5000
#define BUFFER_SIZE 4096

int main() {
    int socket_fd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    char filename[BUFFER_SIZE];
    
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
    
    // Receive file list
    printf("\n--- File List ---\n");
    memset(buffer, 0, BUFFER_SIZE);
    int recv_len = recv(socket_fd, buffer, BUFFER_SIZE - 1, 0);
    
    if (recv_len > 0) {
        printf("%s", buffer);
        
        // Parse file list
        char *line = strtok(buffer, "\r\n");
        if (line && strncmp(line, "OK", 2) == 0) {
            while ((line = strtok(NULL, "\r\n")) != NULL && strlen(line) > 0) {
                printf("  - %s\n", line);
            }
        }
    }
    
    // Request a file
    printf("\nEnter filename to download: ");
    fgets(filename, sizeof(filename), stdin);
    
    // Send filename
    send(socket_fd, filename, strlen(filename), 0);
    
    // Receive response
    memset(buffer, 0, BUFFER_SIZE);
    recv_len = recv(socket_fd, buffer, BUFFER_SIZE - 1, 0);
    
    if (recv_len > 0) {
        buffer[recv_len] = '\0';
        
        if (strncmp(buffer, "OK", 2) == 0) {
            // Extract file size
            long file_size = atol(buffer + 3);
            printf("Downloading file (size: %ld bytes)...\n", file_size);
            
            // Save file
            char output_filename[BUFFER_SIZE];
            strcpy(output_filename, filename);
            
            // Remove \r\n
            int len = strlen(output_filename);
            while (len > 0 && (output_filename[len-1] == '\r' || output_filename[len-1] == '\n')) {
                output_filename[len-1] = '\0';
                len--;
            }
            
            FILE *fp = fopen(output_filename, "wb");
            if (fp) {
                // Write the data already received
                long bytes_to_skip = 0;
                char *data_start = strchr(buffer, '\n');
                if (data_start) {
                    data_start++;
                    fwrite(data_start, 1, recv_len - (data_start - buffer), fp);
                    long bytes_written = recv_len - (data_start - buffer);
                    
                    // Receive remaining data
                    while (bytes_written < file_size) {
                        memset(buffer, 0, BUFFER_SIZE);
                        recv_len = recv(socket_fd, buffer, BUFFER_SIZE, 0);
                        if (recv_len <= 0) break;
                        
                        int to_write = (bytes_written + recv_len > file_size) ? 
                                      (file_size - bytes_written) : recv_len;
                        fwrite(buffer, 1, to_write, fp);
                        bytes_written += to_write;
                    }
                }
                
                fclose(fp);
                printf("File downloaded successfully to: %s\n", output_filename);
            } else {
                printf("Error creating output file\n");
            }
        } else {
            printf("Error: %s", buffer);
        }
    }
    
    close(socket_fd);
    return 0;
}
