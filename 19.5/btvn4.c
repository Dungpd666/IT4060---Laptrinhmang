#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define THREAD_POOL_SIZE 4 // Số lượng luồng tạo sẵn
#define QUEUE_SIZE 100     // Kích thước tối đa của hàng đợi

// --- Cấu trúc Hàng đợi (Queue) chứa các socket của client ---
int client_queue[QUEUE_SIZE];
int q_head = 0;
int q_tail = 0;
int q_count = 0;

// Khởi tạo Mutex và Condition Variable để đồng bộ hóa hàng đợi
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_var = PTHREAD_COND_INITIALIZER;

// Hàm đưa socket vào hàng đợi (Luồng main gọi)
void enqueue(int client_socket) {
    pthread_mutex_lock(&mutex);
    if (q_count < QUEUE_SIZE) {
        client_queue[q_tail] = client_socket;
        q_tail = (q_tail + 1) % QUEUE_SIZE;
        q_count++;
        // Đánh thức 1 luồng công nhân đang chờ
        pthread_cond_signal(&cond_var);
    } else {
        printf("Hang doi day, tu choi ket noi.\n");
        close(client_socket);
    }
    pthread_mutex_unlock(&mutex);
}

// Hàm lấy socket ra khỏi hàng đợi (Luồng công nhân gọi)
int dequeue() {
    pthread_mutex_lock(&mutex);
    // Nếu hàng đợi rỗng, luồng sẽ ngủ và chờ tín hiệu (cond_wait)
    while (q_count == 0) {
        pthread_cond_wait(&cond_var, &mutex);
    }
    int client_socket = client_queue[q_head];
    q_head = (q_head + 1) % QUEUE_SIZE;
    q_count--;
    pthread_mutex_unlock(&mutex);
    return client_socket;
}

// --- Hàm xử lý của các Luồng Công Nhân (Worker Threads) ---
void* worker_thread(void* arg) {
    int thread_id = *(int*)arg;
    free(arg);

    printf("Luong worker %d da san sang...\n", thread_id);

    // Vòng lặp vô hạn: Lấy việc -> Làm việc -> Chờ việc mới
    while (1) {
        int client = dequeue(); // Chặn ở đây nếu không có client nào

        printf("[Luong %d] Dang xu ly client %d\n", thread_id, client);

        // --- Logic HTTP Server từ slide ---
        char buf[2048];
        int ret = recv(client, buf, sizeof(buf) - 1, 0);

        if (ret > 0) {
            buf[ret] = 0; // Đảm bảo kết thúc chuỗi
            puts(buf);    // In request từ trình duyệt ra màn hình console

            // Trả lại kết quả cho client
            char *msg = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n<html><body><h1>Xin chao cac ban</h1></body></html>";
            send(client, msg, strlen(msg), 0);
        }

        // Đóng kết nối
        close(client);
        printf("[Luong %d] Da dong ket noi client %d\n", thread_id, client);
    }
    return NULL;
}

// --- Hàm Main ---
int main() {
    int listener, client;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // 1. Khởi tạo mảng các luồng (Thread Pool) trước khi lắng nghe kết nối
    pthread_t thread_pool[THREAD_POOL_SIZE];
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        int *thread_id = malloc(sizeof(int));
        *thread_id = i + 1;
        pthread_create(&thread_pool[i], NULL, worker_thread, thread_id);
    }

    // 2. Thiết lập socket server
    listener = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(listener, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(listener, 10);
    printf("HTTP Server dang chay tren cong %d (Pre-threading)...\n", PORT);

    // 3. Vòng lặp chính: Chỉ làm nhiệm vụ nhận kết nối và đẩy vào hàng đợi
    while (1) {
        client = accept(listener, (struct sockaddr*)&client_addr, &client_len);
        if (client < 0) continue;

        printf("New client connected: %d\n", client);

        // Đưa client socket vào queue cho các luồng xử lý
        enqueue(client);
    }

    close(listener);
    return 0;
}
