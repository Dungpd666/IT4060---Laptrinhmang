CC = gcc
CFLAGS = -Wall -Wextra -O2

all: student_email_server_nb student_email_client udp_chat

student_email_server_nb: student_email_server_nb.c
	$(CC) $(CFLAGS) -o $@ $<

student_email_client: student_email_client.c
	$(CC) $(CFLAGS) -o $@ $<

udp_chat: udp_chat.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f student_email_server_nb student_email_client udp_chat

.PHONY: all clean
