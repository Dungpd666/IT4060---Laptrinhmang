#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>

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

    char buf[2048];`
    int pos = 0;

    getcwd(buf, 256);
    pos = strlen(buf) + 1; 

    DIR *d = opendir(".");
    struct dirent *dir;
    struct stat st;

    if (d) {
        while ((dir = readdir(d)) != NULL) {
            if (stat(dir->d_name, &st) == 0 && S_ISREG(st.st_mode)) {
                strcpy(buf + pos, dir->d_name);
                pos += strlen(dir->d_name) + 1;

                memcpy(buf + pos, &st.st_size, sizeof(long));
                pos += sizeof(long);
            }
        }
        closedir(d);
    }

    send(s, buf, pos, 0);
    printf("Da gui du lieu thu muc thanh cong!\n");

    close(s);
    return 0;
}