#!/usr/bin/env python3
import socket
import sys
import time

HOST = 'localhost'
PORT = 9001

print(f"Connecting to {HOST}:{PORT}...")
try:
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, PORT))
    print("✓ Connected!")
    
    # Receive the initial prompt
    data = sock.recv(1024)
    print(f"Server says: {data.decode()}", end='')
    
    # Send login
    sock.send(b"admin admin\n")
    
    # Receive response
    data = sock.recv(1024)
    print(f"Server says: {data.decode()}", end='')
    
    # Send a command
    sock.send(b"whoami\n")
    
    # Receive output
    data = sock.recv(2048)
    print(f"Command output:\n{data.decode()}")
    
    sock.close()
except Exception as e:
    print(f"✗ Error: {e}")
    sys.exit(1)
