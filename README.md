# Event Booking System (RC 2025)

This project implements a distributed **Event Booking System** consisting of a multi-threaded Server (ES) and a command-line Client (User). The system manages user accounts, event creation, and ticket reservations using a hybrid approach of **UDP** and **TCP** protocols.

## 🏗️ Project Architecture

The system is designed with a clear separation of concerns between network protocols and business logic:

### 1. Event Server (ES)
- **Multi-protocol**: Simultaneously handles UDP (for lightweight account operations) and TCP (for reliable data and file transfers).
- **Concurrency**: Implements a high-performance **Thread Pool** with a circular task queue to manage multiple clients without blocking the main event loop.
- **Multiplexing**: Utilizes select() to monitor all active listening and communication sockets.
- **Data Persistence**: Automatically serializes the system state (Users, Events, Reservations) to a binary file (server_state.dat) upon shutdown.
- **File Storage**: Manages event description files locally within the event_files/ directory.

### 2. Client (User)
- **Interactive Shell**: Custom CLI with support for full commands and shorthand aliases (e.g., mye, myr).
- **Reliability**: Robust UDP communication logic with built-in timeouts and retry mechanisms to mitigate network packet loss.
- **File Transfer**: Handles binary data streams for uploading and downloading event images/posters over TCP.

---

## 🚀 Getting Started

### Prerequisites
- GCC Compiler
- GNU Make
- Linux-based environment

### Compilation
Build both the server and the client using the root Makefile:

    make clean
    make

This generates two executables:
- ES: The Event Server.
- user: The Client application.

---

## 🛠️ Usage

### Running the Server
    ./ES [-p ESport] [-v]

- -p: Port number (default: 58000 + GroupID).
- -v: Verbose mode (detailed request/response logging for debugging).

### Running the Client
    ./user [-n SES_address] [-p SES_port]

- -n: Server IP or hostname (default: localhost).
- -p: Server Port (default: 58000 + GroupID).

---

## 📝 Protocol Commands

| Command            | Protocol | Description                                     |
|:-------------------|:---------|:------------------------------------------------|
| login              | UDP      | Authenticates or registers a new user.          |
| logout             | UDP      | Terminates the current session.                 |
| unregister         | UDP      | Permanently deletes a user account.             |
| myevents / mye     | UDP      | Lists all events owned by the user.             |
| myreservations / myr| UDP      | Lists all active ticket reservations.           |
| create             | TCP      | Creates a new event with a file upload.         |
| list               | TCP      | Lists all available events in the system.       |
| show               | TCP      | Fetches event details and downloads the file.   |
| reserve            | TCP      | Books a specific number of seats for an event.  |
| close              | TCP      | Manually closes an event (owner-restricted).    |

---

## 📂 Project Structure

.
├── server/
│   ├── src/          # Multi-threaded server implementation
│   ├── include/      # Server headers and structures
│   └── event_files/  # Local storage for event descriptions
├── client/
│   ├── src/          # Client CLI and protocol logic
│   └── include/      # Client headers
├── common/           # Shared protocol constants and utilities
└── Makefile          # Global build system

---

## ⚖️ Safety & Robustness
- **Thread Safety**: Global state protection using pthread_mutex to prevent race conditions during concurrent reservations.
- **Memory Management**: Full cleanup of linked lists and socket descriptors upon exit to prevent leaks.
- **Signal Handling**: Dedicated handlers for SIGINT (Ctrl+C) to ensure a graceful shutdown and SIGPIPE to handle abrupt client disconnections.
- **Input Validation**: Strict protocol parsing using sscanf and strtok to protect against malformed packets.