#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#define BUF_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Su dung: %s <IP> <Port>\n", argv[0]);
        return 1;
    }

    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in serv;
    serv.sin_family = AF_INET;
    serv.sin_addr.s_addr = inet_addr(argv[1]);
    serv.sin_port = htons(atoi(argv[2]));

    if (connect(s, (struct sockaddr *)&serv, sizeof(serv)) < 0) {
        perror("Loi ket noi");
        return 1;
    }

    char buf[BUF_SIZE];
    printf("Da ket noi den server.\n");
    printf("Nhap du lieu de gui lien tuc (go 'exit' de dung):\n");

    while (1) {
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            break;
        }

        if (strcmp(buf, "exit\n") == 0 || strcmp(buf, "exit") == 0) {
            break;
        }

        size_t len = strlen(buf);
        if (send(s, buf, len, 0) < 0) {
            perror("Loi gui du lieu");
            break;
        }
    }

    printf("Dong ket noi client.\n");

    close(s);
    return 0;
}
