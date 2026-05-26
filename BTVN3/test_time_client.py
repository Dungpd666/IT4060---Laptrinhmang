#!/usr/bin/env python3
import socket

HOST = 'localhost'
PORT = 8080

print("Time Server Test Client\n")

try:
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, PORT))
    print("✓ Connected to Time Server\n")
    
    # Test different date formats
    formats = ["dd/mm/yyyy", "dd/mm/yy", "mm/dd/yyyy", "mm/dd/yy"]
    
    for fmt in formats:
        cmd = f"GET_TIME {fmt}\n"
        print(f"Command: {cmd.strip()}")
        sock.send(cmd.encode())
        data = sock.recv(1024)
        print(f"Response: {data.decode().strip()}\n")
    
    sock.close()
    print("✓ Done!")
    
except Exception as e:
    print(f"✗ Error: {e}")
