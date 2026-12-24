# Event Booking System

A concurrent client-server application for managing events and ticket reservations, developed in C for the Computer Networks course at Instituto Superior Técnico (2025/2026).

The system implements an application-layer protocol over TCP and UDP using the POSIX socket interface. It supports concurrent client requests, event management, user authentication, binary file transfers and persistent storage.

## Overview

Users interact with the platform through a command-line application. A central event server processes their requests and maintains the shared state of the system.

The server uses I/O multiplexing and a thread pool to handle requests from multiple clients, while synchronization mechanisms protect shared data.

## Features

- User registration, login, logout and password changes.
- Event creation, listing and closure.
- Seat reservations and reservation history.
- Upload and download of event description files.
- Concurrent request processing.
- Persistent server state.
- Protocol validation and communication error handling.

## Architecture

```mermaid
flowchart TD
    C1[Client 1] -->|TCP / UDP| E
    C2[Client 2] -->|TCP / UDP| E
    C3[Client N] -->|TCP / UDP| E
    E[Event Loop - select] --> Q[Circular Task Queue]
    Q --> W1[Worker Thread]
    Q --> W2[Worker Thread]
    Q --> W3[Worker Thread N]
    W1 --> S[Shared Server State]
    W2 --> S
    W3 --> S
    S --> P[Persistent Storage]
```

## Technologies

C · POSIX Sockets · TCP · UDP · Pthreads · Mutexes · Condition Variables · GNU Make · Linux

## Getting Started

Compile both applications from the root directory:

```bash
make
```

The server executable is generated in `server/ES` and the client executable in `client/user`.

See [INSTALLATION.md](INSTALLATION.md) for compilation instructions and a local demonstration.

## Project Structure

| Directory or file | Purpose |
|---|---|
| `server/src/` | Server implementation |
| `server/include/` | Server structures, constants and function declarations |
| `client/src/` | Interactive client and communication logic |
| `client/include/` | Client structures, constants and function declarations |
| `common/` | Shared definitions |
| `Makefile` | Global build system |

## Technical Documentation

See [REPORT.md](REPORT.md) for the project requirements, architectural decisions, protocol implementation, concurrency model and storage design.

My individual contributions are described in [My Contributions](REPORT.md#my-contributions).

## Team

Developed collaboratively by Joana Cardoso and Francisco Silva.

## Scope

This project implements the communication protocol defined for an academic exercise. It is intended for educational use in a controlled environment rather than production deployment.
