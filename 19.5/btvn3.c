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
#define BUFFER_SIZE 256

// Hàm xử lý từng client
void* handle_client(void* arg) {
    int client_sock = *(int*)arg;
    free(arg); // Giải phóng bộ nhớ con trỏ

    // Tự động giải phóng tài nguyên luồng khi kết thúc
    pthread_detach(pthread_self());

    char buffer[BUFFER_SIZE];
    char *welcome = "Ket noi Time Server thanh cong!\nCu phap: GET_TIME [format]\nCac format: dd/mm/yyyy, dd/mm/yy, mm/dd/yyyy, mm/dd/yy\n> ";
    send(client_sock, welcome, strlen(welcome), 0);

    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0) {
            printf("Mot client da ngat ket noi.\n");
            break;
        }

        // Xóa ký tự xuống dòng (nếu có) do client gửi kèm khi nhấn Enter
        buffer[strcspn(buffer, "\r\n")] = 0;
        if (strlen(buffer) == 0) continue;

        char cmd[64], format[64];
        // Quét dữ liệu client gửi. %s lấy chuỗi không chứa dấu cách.
        int parsed_args = sscanf(buffer, "%63s %63s", cmd, format);

        // 1. Kiểm tra tính hợp lệ của lệnh
        if (parsed_args < 1 || strcmp(cmd, "GET_TIME") != 0) {
            char *err_cmd = "Loi: Lenh khong hop le. Hay su dung GET_TIME [format]\n> ";
            send(client_sock, err_cmd, strlen(err_cmd), 0);
            continue;
        }

        if (parsed_args < 2) {
            char *err_fmt = "Loi: Thieu format. Vui long nhap format.\n> ";
            send(client_sock, err_fmt, strlen(err_fmt), 0);
            continue;
        }

        // Lấy thời gian hiện tại của hệ thống
        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        char time_str[128];
        int valid_format = 1;

        // 2. Kiểm tra và định dạng thời gian theo format yêu cầu
        if (strcmp(format, "dd/mm/yyyy") == 0) {
            strftime(time_str, sizeof(time_str), "%d/%m/%Y\n> ", t);
        }
        else if (strcmp(format, "dd/mm/yy") == 0) {
            strftime(time_str, sizeof(time_str), "%d/%m/%y\n> ", t);
        }
        else if (strcmp(format, "mm/dd/yyyy") == 0) {
            strftime(time_str, sizeof(time_str), "%m/%d/%Y\n> ", t);
        }
        else if (strcmp(format, "mm/dd/yy") == 0) {
            strftime(time_str, sizeof(time_str), "%m/%d/%y\n> ", t);
        }
        else {
            valid_format = 0;
            char *err_fmt2 = "Loi: Format khong duoc ho tro.\n> ";
            send(client_sock, err_fmt2, strlen(err_fmt2), 0);
        }

        // Nếu format hợp lệ, gửi kết quả lại cho client
        if (valid_format) {
            send(client_sock, time_str, strlen(time_str), 0);
        }
    }

    close(client_sock);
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

    printf("Time Server dang chay tren cong %d (Su dung Multithread)...\n", PORT);

    while (1) {
        // Chấp nhận nhiều kết nối
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) continue;

        printf("Co client moi ket noi!\n");

        int *new_sock = malloc(sizeof(int));
        *new_sock = client_sock;

        // Sinh luồng mới cho mỗi client
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void*)new_sock) != 0) {
            perror("Khong the tao luong");
            free(new_sock);
        }
    }

    close(server_sock);
    return 0;
}
