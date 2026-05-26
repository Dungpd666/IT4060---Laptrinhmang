#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// Biến lưu trữ client đang chờ ghép cặp (-1 nghĩa là hàng đợi trống)
int waiting_client = -1;
pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

// Cấu trúc dữ liệu chứa thông tin cặp đôi truyền vào luồng
typedef struct {
    int from_sock;
    int to_sock;
} PairData;

// Hàm xử lý chuyển tiếp tin nhắn (mỗi cặp sẽ có 2 luồng chạy hàm này)
void* forward_message(void* arg) {
    PairData* p = (PairData*)arg;
    int from = p->from_sock;
    int to = p->to_sock;
    free(p); // Giải phóng bộ nhớ con trỏ

    // Đánh dấu luồng tách rời để tự dọn dẹp bộ nhớ khi kết thúc
    pthread_detach(pthread_self());

    char buffer[BUFFER_SIZE];
    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_read = recv(from, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_read <= 0) {
            // Client "from" đã ngắt kết nối
            break;
        }

        // Chuyển tiếp tin nhắn nguyên bản sang client "to"
        send(to, buffer, bytes_read, 0);
    }

    // --- YÊU CẦU: Nếu 1 client ngắt kết nối, client còn lại cũng bị ngắt ---
    // Gọi shutdown(to) để đánh thức và ép hàm recv() của luồng đối diện kết thúc
    shutdown(to, SHUT_RDWR);

    // Đóng socket phía mình quản lý
    close(from);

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

    printf("Pair Chat Server dang chay tren cong %d...\n", PORT);

    while (1) {
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) continue;

        printf("Co 1 client moi ket noi (Socket FD: %d)\n", client_sock);

        // Khóa Mutex để kiểm tra hàng đợi
        pthread_mutex_lock(&mtx);

        if (waiting_client == -1) {
            // Chưa có ai, đẩy client này vào hàng đợi
            waiting_client = client_sock;

            char *msg = "Hien tai chua co ai. Dang cho nguoi ghep cap...\n";
            send(client_sock, msg, strlen(msg), 0);

            pthread_mutex_unlock(&mtx);
        } else {
            // Đã có 1 người đang chờ -> Lấy ra để ghép cặp
            int client1 = waiting_client;
            int client2 = client_sock;

            // Đặt lại hàng đợi về trạng thái trống
            waiting_client = -1;
            pthread_mutex_unlock(&mtx);

            // Thông báo cho cả 2
            char *msg = "Da ghep cap thanh cong! Ban co the bat dau nhan tin.\n";
            send(client1, msg, strlen(msg), 0);
            send(client2, msg, strlen(msg), 0);

            // Tạo luồng 1: Đọc từ Client 1 -> Gửi sang Client 2
            PairData *p1 = malloc(sizeof(PairData));
            p1->from_sock = client1;
            p1->to_sock = client2;

            // Tạo luồng 2: Đọc từ Client 2 -> Gửi sang Client 1
            PairData *p2 = malloc(sizeof(PairData));
            p2->from_sock = client2;
            p2->to_sock = client1;

            pthread_t t1, t2;
            if (pthread_create(&t1, NULL, forward_message, (void*)p1) != 0 ||
                pthread_create(&t2, NULL, forward_message, (void*)p2) != 0) {
                perror("Loi tao luong");
            }
        }
    }

    close(server_sock);
    return 0;
}
