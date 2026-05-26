#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>

#define PORT 8080
#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024

// Cấu trúc lưu trữ thông tin của một Client
typedef struct {
    int socket;
    char id[64];
    char name[64];
} Client;

Client clients[MAX_CLIENTS];
int client_count = 0;

// Mutex để bảo vệ biến chia sẻ (mảng clients và client_count)
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

// Hàm gửi tin nhắn đến tất cả client khác
void broadcast_message(char *message, int sender_socket) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].socket != sender_socket) {
            send(clients[i].socket, message, strlen(message), 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// Hàm xóa client khỏi danh sách khi ngắt kết nối
void remove_client(int socket) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].socket == socket) {
            // Dồn mảng để lấp chỗ trống
            for (int j = i; j < client_count - 1; j++) {
                clients[j] = clients[j + 1];
            }
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// Hàm xử lý luồng cho từng client
void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg); // Giải phóng bộ nhớ con trỏ được cấp phát từ thread chính

    // Đánh dấu luồng tách rời để tự động giải phóng tài nguyên khi kết thúc
    pthread_detach(pthread_self());

    char buffer[BUFFER_SIZE];
    char client_id[64];
    char client_name[64];
    int authenticated = 0;

    // 1. Giai đoạn đăng nhập: Yêu cầu đúng cú pháp "id: name"
    while (!authenticated) {
        char *prompt = "Vui long nhap dung cu phap 'client_id: client_name' (client_name viet lien):\n";
        send(client_sock, prompt, strlen(prompt), 0);

        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0) {
            close(client_sock);
            pthread_exit(NULL); // Dừng luồng nếu client ngắt kết nối sớm
        }

        // Xóa ký tự xuống dòng
        buffer[strcspn(buffer, "\r\n")] = 0;

        // Phân tích cú pháp. "%[^:]: %s" lấy chuỗi trước dấu ':' làm ID, %s lấy 1 từ viết liền sau đó làm name
        if (sscanf(buffer, "%[^:]: %s", client_id, client_name) == 2) {
            authenticated = 1;
            char success_msg[256];
            snprintf(success_msg, sizeof(success_msg), "Dang nhap thanh cong! Chao mung %s (ID: %s)\n", client_name, client_id);
            send(client_sock, success_msg, strlen(success_msg), 0);
        }
    }

    // Thêm client hợp lệ vào danh sách quản lý chung
    pthread_mutex_lock(&clients_mutex);
    clients[client_count].socket = client_sock;
    strcpy(clients[client_count].id, client_id);
    strcpy(clients[client_count].name, client_name);
    client_count++;
    pthread_mutex_unlock(&clients_mutex);

    // 2. Giai đoạn Chat: Nhận và Broadcast dữ liệu
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0) {
            break; // Client đã ngắt kết nối
        }

        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) == 0) continue; // Bỏ qua tin nhắn rỗng

        // Lấy thời gian hiện tại
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        char time_str[64];
        // Format: 2023/05/06 11:00:00PM
        strftime(time_str, sizeof(time_str), "%Y/%m/%d %I:%M:%S%p", t);

        // Tạo chuỗi hoàn chỉnh để gửi
        char send_buffer[BUFFER_SIZE + 256];
        snprintf(send_buffer, sizeof(send_buffer), "%s %s: %s\n", time_str, client_id, buffer);

        // Gửi tới các client khác
        broadcast_message(send_buffer, client_sock);
    }

    // 3. Xử lý khi ngắt kết nối
    remove_client(client_sock);
    close(client_sock);

    // Kết thúc luồng
    pthread_exit(NULL);
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Tạo socket
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind và Listen
    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);
    printf("Chat Server dang chay tren cong %d...\n", PORT);

    while (1) {
        // Chấp nhận kết nối mới
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) continue;

        printf("Co client moi ket noi!\n");

        // Cấp phát bộ nhớ cho client_sock để truyền vào thread (tránh bị ghi đè dữ liệu)
        int *new_sock = malloc(sizeof(int));
        *new_sock = client_sock;

        // Tạo luồng mới xử lý client
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void*)new_sock) != 0) {
            perror("Khong the tao luong");
            free(new_sock);
        }
    }

    close(server_sock);
    return 0;
}
