CC = gcc
CFLAGS = -Wall -Wextra -O2
LDFLAGS = -lpthread

all: student_email_server_nb student_email_client udp_chat file_server file_client chat_server_2person chat_client_2person

student_email_server_nb: student_email_server_nb.c
	$(CC) $(CFLAGS) -o $@ $<

student_email_client: student_email_client.c
	$(CC) $(CFLAGS) -o $@ $<

udp_chat: udp_chat.c
	$(CC) $(CFLAGS) -o $@ $<

file_server: file_server.c
	$(CC) $(CFLAGS) -o $@ $<

file_client: file_client.c
	$(CC) $(CFLAGS) -o $@ $<

chat_server_2person: chat_server_2person.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

chat_client_2person: chat_client_2person.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f student_email_server_nb student_email_client udp_chat file_server file_client chat_server_2person chat_client_2person

.PHONY: all clean
