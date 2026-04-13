#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define DEFAULT_PORT 9090
#define BUF_SIZE 1024
#define NAME_SIZE 128
#define ID_SIZE 64

typedef enum {
    WAIT_NAME = 0,
    WAIT_MSSV = 1,
    DONE = 2
} ClientState;

typedef struct {
    int active;
    int fd;
    ClientState state;
    char line_buf[BUF_SIZE];
    size_t line_len;
    char name[NAME_SIZE];
    char mssv[ID_SIZE];
} Client;

static int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        return -1;
    }
    return 0;
}

static void trim_crlf(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static void send_text(int fd, const char *text) {
    size_t len = strlen(text);
    const char *p = text;

    while (len > 0) {
        ssize_t n = send(fd, p, len, 0);
        if (n > 0) {
            p += n;
            len -= (size_t)n;
            continue;
        }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            continue;
        }
        break;
    }
}

static void close_client(Client *c) {
    if (!c->active) {
        return;
    }
    close(c->fd);
    c->active = 0;
    c->fd = -1;
    c->state = DONE;
    c->line_len = 0;
    c->name[0] = '\0';
    c->mssv[0] = '\0';
}

static void normalize_mssv(const char *src, char *dst, size_t dst_size) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dst_size; ++i) {
        char ch = src[i];
        if ((ch >= '0' && ch <= '9') ||
            (ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z')) {
            if (ch >= 'A' && ch <= 'Z') {
                ch = (char)(ch - 'A' + 'a');
            }
            dst[j++] = ch;
        }
    }
    dst[j] = '\0';
}

static void normalize_word(const char *src, char *dst, size_t dst_size) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dst_size; ++i) {
        char ch = src[i];
        if ((ch >= '0' && ch <= '9') ||
            (ch >= 'a' && ch <= 'z') ||
            (ch >= 'A' && ch <= 'Z')) {
            if (ch >= 'A' && ch <= 'Z') {
                ch = (char)(ch - 'A' + 'a');
            }
            dst[j++] = ch;
        }
    }
    dst[j] = '\0';
}

static void extract_last_name_part(const char *full_name, char *last_part, size_t last_part_size) {
    const char *end = full_name + strlen(full_name);
    const char *start = end;

    while (start > full_name && (*(start - 1) == ' ' || *(start - 1) == '\t')) {
        --start;
    }
    end = start;

    while (start > full_name && *(start - 1) != ' ' && *(start - 1) != '\t') {
        --start;
    }

    char raw_last[NAME_SIZE];
    size_t len = (size_t)(end - start);
    if (len >= sizeof(raw_last)) {
        len = sizeof(raw_last) - 1;
    }

    memcpy(raw_last, start, len);
    raw_last[len] = '\0';

    normalize_word(raw_last, last_part, last_part_size);
}

static void extract_prefix_initials(const char *full_name, char *initials, size_t initials_size) {
    size_t j = 0;
    const char *p = full_name;

    while (*p != '\0') {
        while (*p == ' ' || *p == '\t') {
            ++p;
        }
        if (*p == '\0') {
            break;
        }

        const char *word_start = p;
        while (*p != '\0' && *p != ' ' && *p != '\t') {
            ++p;
        }

        const char *q = p;
        while (*q == ' ' || *q == '\t') {
            ++q;
        }

        if (*q == '\0') {
            break;
        }

        char first[2] = {word_start[0], '\0'};
        char normalized[2];
        normalize_word(first, normalized, sizeof(normalized));
        if (normalized[0] != '\0' && j + 1 < initials_size) {
            initials[j++] = normalized[0];
        }
    }

    initials[j] = '\0';
}

static void reply_email_and_close(Client *c) {
    char name_part[NAME_SIZE];
    char initials_part[NAME_SIZE];
    char mssv_norm[ID_SIZE];
    char mssv_short[ID_SIZE];
    char response[BUF_SIZE];

    extract_last_name_part(c->name, name_part, sizeof(name_part));
    extract_prefix_initials(c->name, initials_part, sizeof(initials_part));
    normalize_mssv(c->mssv, mssv_norm, sizeof(mssv_norm));

    if (strlen(mssv_norm) > 2 && mssv_norm[0] == '2' && mssv_norm[1] == '0') {
        snprintf(mssv_short, sizeof(mssv_short), "%s", mssv_norm + 2);
    } else {
        snprintf(mssv_short, sizeof(mssv_short), "%s", mssv_norm);
    }

    if (name_part[0] == '\0' || mssv_norm[0] == '\0') {
        snprintf(response, sizeof(response),
                 "Thong tin khong hop le. Vui long ket noi lai.\n");
    } else {
        snprintf(response, sizeof(response),
                 "Xin chao %s\nEmail sinh vien du kien: %s.%s%s@sis.hust.edu.vn\n",
                 c->name[0] ? c->name : "ban",
                 name_part,
                 initials_part,
                 mssv_short);
    }

    send_text(c->fd, response);
    close_client(c);
}

static int process_line(Client *c, const char *line) {
    if (c->state == WAIT_NAME) {
        snprintf(c->name, sizeof(c->name), "%s", line);
        c->state = WAIT_MSSV;
        send_text(c->fd, "Nhap MSSV: ");
        return 0;
    }

    if (c->state == WAIT_MSSV) {
        snprintf(c->mssv, sizeof(c->mssv), "%s", line);
        reply_email_and_close(c);
        return 1;
    }

    return 0;
}

static int handle_client_read(Client *c) {
    char tmp[BUF_SIZE];

    for (;;) {
        ssize_t n = recv(c->fd, tmp, sizeof(tmp) - 1, 0);
        if (n > 0) {
            for (ssize_t i = 0; i < n; ++i) {
                char ch = tmp[i];
                if (ch == '\n') {
                    c->line_buf[c->line_len] = '\0';
                    trim_crlf(c->line_buf);
                    if (process_line(c, c->line_buf)) {
                        return -1;
                    }
                    c->line_len = 0;
                } else if (ch != '\r') {
                    if (c->line_len + 1 < sizeof(c->line_buf)) {
                        c->line_buf[c->line_len++] = ch;
                    }
                }
            }
            continue;
        }

        if (n == 0) {
            return -1;
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;
        }

        return -1;
    }
}

int main(int argc, char **argv) {
    int port = DEFAULT_PORT;
    int listen_fd;
    struct sockaddr_in server_addr;
    Client clients[FD_SETSIZE];

    if (argc >= 2) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Port khong hop le\n");
            return 1;
        }
    }

    for (int i = 0; i < FD_SETSIZE; ++i) {
        clients[i].active = 0;
        clients[i].fd = -1;
        clients[i].state = WAIT_NAME;
        clients[i].line_len = 0;
        clients[i].name[0] = '\0';
        clients[i].mssv[0] = '\0';
    }

    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(listen_fd);
        return 1;
    }

    if (set_nonblocking(listen_fd) < 0) {
        perror("fcntl");
        close(listen_fd);
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((unsigned short)port);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(listen_fd);
        return 1;
    }

    if (listen(listen_fd, 32) < 0) {
        perror("listen");
        close(listen_fd);
        return 1;
    }

    printf("Email server non-blocking dang chay tren port %d\n", port);

    for (;;) {
        fd_set read_fds;
        int max_fd = listen_fd;

        FD_ZERO(&read_fds);
        FD_SET(listen_fd, &read_fds);

        for (int i = 0; i < FD_SETSIZE; ++i) {
            if (clients[i].active) {
                FD_SET(clients[i].fd, &read_fds);
                if (clients[i].fd > max_fd) {
                    max_fd = clients[i].fd;
                }
            }
        }

        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("select");
            break;
        }

        if (FD_ISSET(listen_fd, &read_fds)) {
            for (;;) {
                struct sockaddr_in cli_addr;
                socklen_t cli_len = sizeof(cli_addr);
                int client_fd = accept(listen_fd, (struct sockaddr *)&cli_addr, &cli_len);

                if (client_fd < 0) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    }
                    perror("accept");
                    break;
                }

                if (set_nonblocking(client_fd) < 0) {
                    close(client_fd);
                    continue;
                }

                int slot = -1;
                for (int i = 0; i < FD_SETSIZE; ++i) {
                    if (!clients[i].active) {
                        slot = i;
                        break;
                    }
                }

                if (slot < 0) {
                    send_text(client_fd, "Server dang qua tai, thu lai sau.\n");
                    close(client_fd);
                    continue;
                }

                clients[slot].active = 1;
                clients[slot].fd = client_fd;
                clients[slot].state = WAIT_NAME;
                clients[slot].line_len = 0;
                clients[slot].name[0] = '\0';
                clients[slot].mssv[0] = '\0';

                send_text(client_fd, "Nhap ho ten: ");
            }
        }

        for (int i = 0; i < FD_SETSIZE; ++i) {
            if (!clients[i].active) {
                continue;
            }
            if (FD_ISSET(clients[i].fd, &read_fds)) {
                if (handle_client_read(&clients[i]) < 0) {
                    close_client(&clients[i]);
                }
            }
        }
    }

    for (int i = 0; i < FD_SETSIZE; ++i) {
        if (clients[i].active) {
            close_client(&clients[i]);
        }
    }
    close(listen_fd);
    return 0;
}
