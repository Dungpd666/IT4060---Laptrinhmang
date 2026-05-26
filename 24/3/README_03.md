# Homework Exercise 03.01 & 03.02 - Network Programming Solutions

This directory contains implementations for two network programming exercises:

## Exercise 03.01 - File Server Application

### Files:
- `file_server.c` - Server that sends a list of files to clients
- `file_client.c` - Client that requests and downloads files

### How it works:
1. **Server Side:**
   - Listens on port 5000
   - When a client connects, sends a list of available files from the `./files` directory
   - Format: "OK N\r\n" followed by N filenames separated by \r\n
   - If no files exist, sends "ERROR No files to download\r\n"
   - When client requests a file, sends "OK SIZE\r\n" followed by the file content
   - If file not found, sends "ERROR File not found\r\n"

2. **Client Side:**
   - Connects to server at 127.0.0.1:5000
   - Receives and displays the list of available files
   - Prompts user to enter a filename
   - Downloads the file and saves it locally

### Compilation:
```bash
gcc -Wall -Wextra -O2 -o file_server file_server.c
gcc -Wall -Wextra -O2 -o file_client file_client.c
```

### Usage:
```bash
# Terminal 1: Start the server
./file_server

# Terminal 2: Run the client
./file_client
# Enter filename when prompted, e.g., "test.txt"
```

### Setup:
Create a `files` directory with test files:
```bash
mkdir -p files
echo "Hello World" > files/test.txt
echo "Test file 2" > files/sample.txt
```

---

## Exercise 03.02 - Two-Person Chat Application

### Files:
- `chat_server_2person.c` - Server that pairs clients and relays messages
- `chat_client_2person.c` - Client for chatting with another user

### How it works:
1. **Server Side:**
   - Listens on port 5001
   - Maintains a queue of connected clients
   - When 2 clients are in the queue, they are paired together
   - Messages from one client are forwarded to the paired client
   - If one client disconnects, the other is notified

2. **Client Side:**
   - Connects to server at 127.0.0.1:5001
   - Waits in queue until another client connects
   - Once paired, allows two-way real-time chat
   - Uses threads for simultaneous sending and receiving

### Compilation:
```bash
gcc -Wall -Wextra -O2 -lpthread -o chat_server_2person chat_server_2person.c
gcc -Wall -Wextra -O2 -lpthread -o chat_client_2person chat_client_2person.c
```

### Usage:
```bash
# Terminal 1: Start the server
./chat_server_2person

# Terminal 2: Start first client
./chat_client_2person
# Type messages and press Enter

# Terminal 3: Start second client
./chat_client_2person
# Type messages and press Enter
# Messages from the other client will appear
```

### Features:
- Real-time bidirectional communication
- Automatic client pairing when 2 clients connect
- Threaded message handling
- Graceful disconnection handling

---

## Compiling Everything:
```bash
make
```

## Cleaning:
```bash
make clean
```

---

## Notes:
- Both applications use TCP sockets
- File server stores files in `./files` directory
- Chat server uses pthread for concurrent client handling
- Default ports: File Server (5000), Chat Server (5001)
- All connections are on localhost (127.0.0.1)
