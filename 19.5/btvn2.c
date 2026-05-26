#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 9000
#define BUFFER_SIZE 1024

// Mutex để bảo vệ quá trình ghi nối tiếp vào file out.txt chung
pthread_mutex_t file_mutex = PTHREAD_MUTEX_INITIALIZER;

// Hàm kiểm tra đăng nhập từ file users.txt
int check_login(const char* target_user, const char* target_pass) {
    FILE* file = fopen("users.txt", "r");
    if (!file) {
        perror("Khong the mo file users.txt (Hay chac chan ban da tao file nay)");
        return 0; // Lỗi mở file
    }

    char line[256];
    char f_user[128], f_pass[128];

    // Đọc từng dòng trong file
    while (fgets(line, sizeof(line), file)) {
        // Lấy user và pass từ dòng hiện tại
        if (sscanf(line, "%127s %127s", f_user, f_pass) == 2) {
            // So sánh
            if (strcmp(target_user, f_user) == 0 && strcmp(target_pass, f_pass) == 0) {
                fclose(file);
                return 1; // Đăng nhập thành công
            }
        }
    }

    fclose(file);
    return 0; // Đăng nhập thất bại
}

// Hàm xử lý từng client
void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg);
    pthread_detach(pthread_self()); // Tự động dọn dẹp khi luồng kết thúc

    char buffer[BUFFER_SIZE];
    char user[128], pass[128];
    int authenticated = 0;

    // --- 1. Giai đoạn Xác thực (Login) ---
    while (!authenticated) {
        char *prompt = "Yeu cau dang nhap. Nhap 'user pass' (cach nhau boi dau cach):\n> ";
        send(client_sock, prompt, strlen(prompt), 0);

        memset(buffer, 0, BUFFER_SIZE);
        int bytes_recv = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_recv <= 0) {
            close(client_sock);
            pthread_exit(NULL);
        }

        // Tách chuỗi lấy user và pass
        if (sscanf(buffer, "%127s %127s", user, pass) == 2) {
            if (check_login(user, pass)) {
                authenticated = 1;
                char *success = "Dang nhap thanh cong!\n";
                send(client_sock, success, strlen(success), 0);
            } else {
                char *fail = "Sai tai khoan hoac mat khau. Vui long thu lai.\n";
                send(client_sock, fail, strlen(fail), 0);
            }
        } else {
            char *invalid = "Sai cu phap. Vui long nhap: user pass\n";
            send(client_sock, invalid, strlen(invalid), 0);
        }
    }

    // --- 2. Giai đoạn Chờ lệnh và Thực thi (Telnet) ---
    while (1) {
        char *cmd_prompt = "telnet> ";
        send(client_sock, cmd_prompt, strlen(cmd_prompt), 0);

        memset(buffer, 0, BUFFER_SIZE);
        int bytes_recv = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_recv <= 0) break;

        // Xóa ký tự xuống dòng ở cuối lệnh
        buffer[strcspn(buffer, "\r\n")] = 0;

        if (strlen(buffer) == 0) continue; // Bỏ qua nếu nhấn Enter không
        if (strcmp(buffer, "exit") == 0) break; // Lệnh thoát

        // Tạo tên file tạm thời độc nhất cho luồng này
        char temp_file[64];
        snprintf(temp_file, sizeof(temp_file), "temp_out_%lu.txt", pthread_self());

        // Ghép lệnh: system("lenh_cua_client > temp_out_xxx.txt 2>&1")
        // 2>&1 giúp bắt cả thông báo lỗi (nếu gõ sai lệnh) thay vì chỉ bắt output chuẩn
        char sys_cmd[BUFFER_SIZE + 100];
        snprintf(sys_cmd, sizeof(sys_cmd), "%s > %s 2>&1", buffer, temp_file);

        // Thực thi lệnh
        system(sys_cmd);

        // Đọc kết quả từ file tạm, gửi cho client & ghi tiếp vào out.txt
        FILE *f_temp = fopen(temp_file, "r");
        if (f_temp) {
            // Khóa Mutex: Đảm bảo chỉ 1 thread được ghi vào out.txt tại 1 thời điểm
            pthread_mutex_lock(&file_mutex);
            // Mở out.txt ở chế độ 'a' (append - ghi tiếp/tạo mới nếu chưa có)
            FILE *f_out = fopen("out.txt", "a");

            if (f_out) {
                fprintf(f_out, "\n--- Lenh '%s' do user '%s' chay ---\n", buffer, user);
            }

            char read_buf[BUFFER_SIZE];
            // Đọc từng dòng của kết quả
            while (fgets(read_buf, sizeof(read_buf), f_temp)) {
                // Gửi về client
                send(client_sock, read_buf, strlen(read_buf), 0);
                // Ghi vào out.txt
                if (f_out) fputs(read_buf, f_out);
            }

            if (f_out) fclose(f_out);
            pthread_mutex_unlock(&file_mutex); // Mở khóa Mutex

            fclose(f_temp);
            remove(temp_file); // Xóa file tạm
        }
    }

    printf("Client '%s' da ngat ket noi.\n", user);
    close(client_sock);
    pthread_exit(NULL);
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 10);
    printf("Telnet Server dang chay tren cong %d...\n", PORT);

    while (1) {
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) continue;

        printf("Co client moi ket noi!\n");

        int *new_sock = malloc(sizeof(int));
        *new_sock = client_sock;

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void*)new_sock) != 0) {
            perror("Khong the tao luong");
            free(new_sock);
        }
    }

    close(server_sock);
    return 0;
}
