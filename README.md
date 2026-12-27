# MiniRedis

A lightweight Redis-inspired in-memory key-value store implemented in C++17.

## Architecture

```text
          Client 1          Client 2
              \               /
               \             /
                TCP (Winsock)
                     |
                MiniRedis Server
                     |
               Command Parser
                     |
             Thread-Safe Access
                     |
              MiniRedis Engine
                /         \
          Hash Map      LRU List
                \         /
                 TTL Logic
                     |
              Persistence
                 (dump.txt)

```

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


## Architecture

MiniRedis follows a client-server architecture.

```text
             Client 1          Client 2
                |                 |
                +--------+--------+
                         |
                    TCP / Winsock
                         |
                  MiniRedis Server
                         |
              +----------+----------+
              |                     |
         Client Thread         Client Thread
              |                     |
              +----------+----------+
                         |
                  Shared Database
                         |
             +-----------+-----------+
             |           |           |
          Hash Map    LRU List    TTL Expiry
             |           |           |
             +-----------+-----------+
                         |
                  Persistence Layer
                         |
                      dump.txt
```

### Core Components

- **MiniRedis:** Manages key-value storage and command execution.
- **Hash Map:** Provides efficient key lookup.
- **Doubly Linked List:** Maintains LRU ordering for cache eviction.
- **TTL Management:** Automatically expires keys after their configured lifetime.
- **TCP Server:** Accepts client connections and processes commands.
- **Thread Synchronization:** Uses mutexes to protect shared database operations.
- **Persistence:** Saves database state to a file and restores it when the server starts.

## Usage Example

Start the server, then connect using the client.

```text
MiniRedis> add user 100 60
Added

MiniRedis> show user
100

MiniRedis> ttl user
54 seconds

MiniRedis> size
1

MiniRedis> showall
KEY -> user
VALUE -> 100

MiniRedis> remove user
Deletion successful

```

## Testing

The following behaviors were tested:

- **LRU Eviction:** Verified least recently used key eviction when capacity is exceeded.
- **TTL Expiration:** Verified automatic removal of keys after their time-to-live expires.
- **Persistence:** Verified data recovery after shutting down and restarting the server.
- **Concurrent Clients:** Verified shared database access across multiple TCP clients.
- **Connection Handling:** Verified individual client disconnection and server shutdown.
