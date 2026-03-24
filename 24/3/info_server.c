#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8888

void read_string(int sock, char *buffer) {
    int i = 0;
    while (read(sock, &buffer[i], 1) > 0) {
        if (buffer[i] == '\0') break;
        i++;
    }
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

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 3);

    printf("Server dang cho ket noi...\n");
    new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);

    char current_dir[256];
    read_string(new_socket, current_dir);
    printf("%s\n", current_dir);

    long f_size;
    char f_name[256];

    while (read(new_socket, &f_size, sizeof(f_size)) > 0) {
        read_string(new_socket, f_name);
        printf("%s - %ld bytes\n", f_name, f_size);
    }

    close(new_socket);
    close(server_fd);
    return 0;
}