#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>       // Thư viện luồng
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <dirent.h>
#include <sys/stat.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define TARGET_DIR "./shared_files"

// Hàm xử lý giao tiếp với 1 client (chạy trong luồng riêng)
void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg); // Giải phóng con trỏ

    // Tự động dọn dẹp tài nguyên khi luồng kết thúc
    pthread_detach(pthread_self());

    DIR *d;
    struct dirent *dir;
    int file_count = 0;
    char file_list[8192] = "";

    // 1. Mở thư mục và lấy danh sách file
    d = opendir(TARGET_DIR);
    if (d) {
        while ((dir = readdir(d)) != NULL) {
            if (dir->d_type == DT_REG) { // Chỉ lấy file
                file_count++;
                strcat(file_list, dir->d_name);
                strcat(file_list, "\r\n");
            }
        }
        closedir(d);
    }

    // 2. Không có file nào -> Báo lỗi và đóng kết nối
    if (file_count == 0) {
        char *err_msg = "ERROR No files to download\r\n";
        send(client_sock, err_msg, strlen(err_msg), 0);
        close(client_sock);
        pthread_exit(NULL); // Kết thúc luồng
    }

    // 3. Có file -> Gửi OK N và danh sách file
    char header[64];
    snprintf(header, sizeof(header), "OK %d\r\n", file_count);
    send(client_sock, header, strlen(header), 0);
    send(client_sock, file_list, strlen(file_list), 0);
    send(client_sock, "\r\n", 2, 0);

    // 4. Chờ client gửi tên file để tải
    char buffer[BUFFER_SIZE];
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0) break; // Client ngắt kết nối

        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) == 0) continue;

        char filepath[2048];
        snprintf(filepath, sizeof(filepath), "%s/%s", TARGET_DIR, buffer);

        struct stat file_stat;
        if (stat(filepath, &file_stat) == 0 && S_ISREG(file_stat.st_mode)) {
            // File tồn tại, gửi kích thước
            char file_header[128];
            snprintf(file_header, sizeof(file_header), "OK %ld\r\n", file_stat.st_size);
            send(client_sock, file_header, strlen(file_header), 0);

            // Đọc và gửi nội dung file
            FILE *fp = fopen(filepath, "rb");
            if (fp) {
                char file_buf[BUFFER_SIZE];
                int bytes_read;
                while ((bytes_read = fread(file_buf, 1, BUFFER_SIZE, fp)) > 0) {
                    send(client_sock, file_buf, bytes_read, 0);
                }
                fclose(fp);
            }
            break; // Gửi xong thì thoát vòng lặp để đóng kết nối
        } else {
            // File không tồn tại
            char *err_msg = "ERROR File not found. Vui long nhap lai.\r\n";
            send(client_sock, err_msg, strlen(err_msg), 0);
        }
    }

    close(client_sock);
    pthread_exit(NULL); // Kết thúc luồng
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Tạo thư mục chia sẻ file nếu chưa có
    mkdir(TARGET_DIR, 0777);

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);

    printf("File Server dang chay tren cong %d (Da luong - pthread)...\n", PORT);

    while (1) {
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) continue;

        printf("Co client moi ket noi!\n");

        // Cấp phát bộ nhớ cho socket để truyền vào luồng (tránh ghi đè)
        int *new_sock = malloc(sizeof(int));
        *new_sock = client_sock;

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void*)new_sock) != 0) {
            perror("Loi tao luong");
            free(new_sock);
        }
    }

    close(server_sock);
    return 0;
}
