#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>

#define PORT 5000
#define BUFFER_SIZE 4096
#define MAX_FILES 100
#define FILE_DIR "./files"

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len;
    char buffer[BUFFER_SIZE];
    char **files;
    int file_count = 0;
    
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
    
    printf("File server listening on port %d\n", PORT);
    printf("File directory: %s\n", FILE_DIR);
    
    while (1) {
        client_addr_len = sizeof(client_addr);
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_addr_len);
        
        if (client_socket < 0) {
            perror("accept");
            continue;
        }
        
        printf("Client connected: %s\n", inet_ntoa(client_addr.sin_addr));
        
        // Get list of files in directory
        files = malloc(MAX_FILES * sizeof(char*));
        file_count = 0;
        
        DIR *dir = opendir(FILE_DIR);
        if (dir != NULL) {
            struct dirent *entry;
            while ((entry = readdir(dir)) != NULL) {
                if (entry->d_type == DT_REG) { // Regular file
                    files[file_count] = malloc(strlen(entry->d_name) + 1);
                    strcpy(files[file_count], entry->d_name);
                    file_count++;
                }
            }
            closedir(dir);
        }
        
        // Send file list
        if (file_count == 0) {
            sprintf(buffer, "ERROR No files to download\r\n");
            send(client_socket, buffer, strlen(buffer), 0);
        } else {
            sprintf(buffer, "OK %d\r\n", file_count);
            send(client_socket, buffer, strlen(buffer), 0);
            
            for (int i = 0; i < file_count; i++) {
                sprintf(buffer, "%s\r\n", files[i]);
                send(client_socket, buffer, strlen(buffer), 0);
            }
            
            send(client_socket, "\r\n", 2, 0);
        }
        
        // Receive file request
        memset(buffer, 0, BUFFER_SIZE);
        int recv_len = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
        
        if (recv_len > 0) {
            // Remove \r\n from filename
            char filename[BUFFER_SIZE];
            strcpy(filename, buffer);
            
            // Remove trailing whitespace and \r\n
            int len = strlen(filename);
            while (len > 0 && (filename[len-1] == '\r' || filename[len-1] == '\n' || filename[len-1] == ' ')) {
                filename[len-1] = '\0';
                len--;
            }
            
            // Check if file exists
            char filepath[BUFFER_SIZE];
            sprintf(filepath, "%s/%s", FILE_DIR, filename);
            
            struct stat st;
            if (stat(filepath, &st) == 0 && S_ISREG(st.st_mode)) {
                // File exists - send OK with file size
                long file_size = st.st_size;
                sprintf(buffer, "OK %ld\r\n", file_size);
                send(client_socket, buffer, strlen(buffer), 0);
                
                // Send file content
                int fd = open(filepath, O_RDONLY);
                if (fd >= 0) {
                    int bytes_read;
                    while ((bytes_read = read(fd, buffer, BUFFER_SIZE)) > 0) {
                        send(client_socket, buffer, bytes_read, 0);
                    }
                    close(fd);
                }
            } else {
                // File not found
                sprintf(buffer, "ERROR File not found\r\n");
                send(client_socket, buffer, strlen(buffer), 0);
            }
        }
        
        // Clean up
        for (int i = 0; i < file_count; i++) {
            free(files[i]);
        }
        free(files);
        
        close(client_socket);
    }
    
    close(server_socket);
    return 0;
}
