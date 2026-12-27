# MiniRedis

A lightweight Redis-inspired in-memory key-value store implemented in C++17.

## Features

- Key-value storage using hash maps
- LRU cache eviction
- TTL-based key expiration
- Persistent storage using file I/O
- TCP client-server communication using Winsock
- Multiple concurrent client connections
- Thread-safe database operations

## Supported Commands

| Command | Description |
|---|---|
| `add <key> <value> [ttl]` | Add or update a key |
| `show <key>` | Retrieve a value |
| `remove <key>` | Delete a key |
| `showall` | Display all keys |
| `ttl <key>` | Check remaining key lifetime |
| `size` | Display number of keys |
| `clear` | Delete all keys |
| `help` | Display available commands |
| `shutdown` | Stop the server |

## Build and Run

Run `run.bat` from the project root.

This builds the server and client using GCC and starts the MiniRedis server.

Open another terminal and run `client.exe` to connect.

## Technologies

- C++17
- STL
- Winsock2
- Multithreading
- Mutexes and atomic variables
- File I/O