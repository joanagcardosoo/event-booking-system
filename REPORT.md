# Event Booking System - Technical Report

## 1. Project Context

The objective of this Computer Networks project was to develop an event reservation platform using the socket programming interface in C.

The specification required two applications: an Event Reservation Server (ES) and a User Application. Multiple instances of the client application should be able to communicate with a central server, potentially running on different machines.

The communication protocol was defined by the project specification, including its commands, message formats, response codes and transport protocols.

Beyond implementing the required functionality, the project involved designing the server architecture, organizing persistent data, handling concurrent requests and managing communication failures.

## 2. System Architecture

The system follows a client-server model.

The server maintains the authoritative state of the platform, including registered users, events and reservations. Clients communicate with the server to obtain information or request changes to that state.

This separation allows multiple clients to interact with the same platform without maintaining independent copies of the event database.

### Client application

The client provides an interactive command-line interface responsible for:

- Reading and interpreting user commands.
- Validating command arguments.
- Maintaining information about the current user session.
- Constructing protocol messages.
- Communicating with the server over TCP or UDP.
- Interpreting responses and displaying results.
- Uploading and downloading event description files.

The command interface is separated from the underlying communication functions. This keeps the logic of individual operations independent from the mechanisms used to exchange data with the server.

### Server application

The server is responsible for:

- Listening for incoming TCP and UDP requests.
- Dispatching requests to worker threads.
- Parsing and validating protocol messages.
- Managing users, events and reservations.
- Coordinating concurrent access to shared state.
- Storing and recovering persistent data.
- Managing event description files.

The implementation separates network connection management, request handling, business logic and storage into different source files.

## 3. Communication Protocol

The project specification required both TCP and UDP communication.

These protocols offer different transport-layer services, which makes each appropriate for different types of application operations.

### UDP communication

UDP is a connectionless protocol. A client can send a datagram directly to the server without first establishing a connection.

The application uses UDP for lightweight request-response operations:

| Command | Purpose |
|---|---|
| login | Authenticate or register a user |
| logout | End the current user session |
| unregister | Remove a user registration |
| myevents / mye | List events created by the current user |
| myreservations / myr | List the user's reservations |

Because UDP does not guarantee delivery, the client configures a reception timeout and handles situations in which a response is not received.

The implementation reports communication failures rather than assuming that a request has been successfully processed.

### TCP communication

TCP provides a reliable, ordered byte stream between communicating applications.

The specification assigns TCP to event management, file transfer and operations requiring a reliable connection:

| Command | Purpose |
|---|---|
| create | Create an event and upload its description file |
| list | Retrieve available events |
| show | Retrieve details and download an event description |
| reserve | Reserve seats for an event |
| close | Close an event |
| changePass | Change the current user's password |

For these operations, the client establishes a TCP connection, exchanges the required messages and closes the connection after the interaction.

### Application-layer message handling

The application protocol defines the structure of requests and responses, including command identifiers, parameters, status codes and message delimiters.

The client translates interactive commands into the appropriate protocol messages. The server interprets received requests, checks their validity and returns a response corresponding to the outcome of the requested operation.

This separation between the application and transport layers is important: TCP and UDP transport data, while the application-layer protocol determines the meaning of that data.

## 4. TCP Stream Processing and File Transfer

One important challenge in socket programming is that TCP does not preserve application message boundaries.

A single read operation may return only part of a message. Similarly, a write operation may transmit fewer bytes than requested.

To accommodate this behavior, the project implements communication utilities that repeatedly read or write data until the expected amount of information has been processed.

The implementation also distinguishes between textual protocol fields and binary file contents.

When an event is created, the protocol includes information about the associated description file and its size. The receiving application processes the expected file contents using the announced size rather than relying on textual message delimiters.

When displaying an event, the client performs the corresponding download operation and stores the received file locally. It also generates a unique local filename when necessary to avoid overwriting existing files.

These mechanisms allow the application to transfer different file formats, including images, without interpreting their binary contents as ordinary text.

## 5. Concurrency and Server Architecture

The project specification required the server to accept requests from multiple client applications.

A purely sequential server would have to complete the processing of one request before handling the next. Consequently, a longer operation, such as a file transfer, could delay unrelated clients.

The implementation addresses this through a combination of I/O multiplexing and concurrent request processing.

### I/O multiplexing

The server creates separate TCP and UDP sockets and uses select() to monitor them simultaneously.

The main event loop waits until either a UDP datagram is available or a new TCP connection arrives.

This allows one execution flow to monitor both communication channels without continuously polling them.

When a request arrives, the main loop dispatches it to the task queue rather than performing the entire operation itself.

### Thread pool

Instead of creating a new thread for every incoming request, the server maintains a pool of worker threads.

The number of workers is selected during initialization according to the available processor cores.

Incoming requests are represented as tasks containing the information necessary for their processing.

UDP tasks contain the received message and client addressing information. TCP tasks contain the accepted connection descriptor.

Workers retrieve tasks from the queue and execute the corresponding request handlers independently of the main event loop.

This design separates request reception from request execution and reduces the overhead associated with repeatedly creating threads.

### Circular task queue

The task queue is implemented using a bounded circular buffer.

Its front and rear positions identify where tasks should be retrieved and inserted. Circular indexing allows the allocated buffer to be reused without shifting existing elements.

The queue acts as a producer-consumer structure:

- The main event loop produces tasks.
- Worker threads consume tasks.
- A mutex coordinates access to the queue.
- A condition variable allows idle workers to wait for new work.

This avoids busy waiting and ensures that concurrent modifications to the queue are synchronized.

Because the queue has a fixed capacity, the implementation also includes handling for requests arriving when the queue is full.

## 6. Shared State and Synchronization

Concurrent request processing introduces the possibility that multiple threads may attempt to inspect or modify the same data at the same time.

This is particularly relevant to reservations, since the decision to accept a reservation depends on the number of seats that remain available.

The server uses a mutex to coordinate access to its shared database state.

Operations involving event creation, reservation management, account changes and other shared data are processed with synchronization around the relevant state accesses.

For example, the reservation operation must consider the current event status and remaining capacity together with the subsequent update of the reservation records.

Protecting related operations within a synchronized region is intended to prevent inconsistent updates when multiple clients interact with the same event.

The implementation uses a separate synchronization mechanism for the task queue. Queue management and database state management therefore have distinct responsibilities.

## 7. Data Model and Persistence

The server maintains information about users, events and reservations using dynamically allocated structures organized into linked lists.

Users have associated account information and reservation records. Events contain their identifying information, ownership, scheduling information, capacity and associated reservations.

### Choice of storage architecture

The project guide proposed a directory-based organization for storing user and event information.

Our implementation instead keeps the operational database in memory and serializes its contents to a binary state file.

This design allows request handlers to work directly with shared in-memory data structures while the server is running.

It also provides a way to restore previously recorded information without requiring an external database system.

### Saving and restoring state

During normal shutdown, the server writes the relevant user, event and reservation information to its state file.

At startup, it reads the stored information and reconstructs the linked structures used by the running application.

Because linked structures contain process-specific pointers, restoring them requires recreating the relationships between allocated objects rather than relying on pointers from a previous process.

The serialization process uses synchronization to coordinate access to the server state while it is being written.

### Event description files

Event attachments are stored separately from the serialized database.

This separates structured application state from potentially larger binary files and allows event descriptions to be transferred independently.

The server creates its local event storage directory when required.

## 8. Event Lifecycle and Business Logic

The application implements the event lifecycle defined by the specification.

Events are registered with an identifier, owner, scheduled date and time, description file and capacity.

The server evaluates whether an event is still accepting reservations by considering relevant factors such as:

- Its scheduled date.
- Whether its owner has closed it.
- The number of available and reserved seats.

Reservation requests are checked against the event's current status and capacity.

Date and time validation is implemented separately from the communication logic, including checks for calendar validity and whether an event is scheduled in the future.

These mechanisms ensure that the application's business rules remain independent from the details of TCP and UDP transport.

## 9. Robustness and Error Handling

The specification required the client and server to handle incorrect messages and communication errors without abruptly terminating.

The implementation includes mechanisms for:

- Command and parameter validation.
- Protocol message parsing.
- Handling partial TCP reads and writes.
- Reception timeouts.
- File transfer error handling.
- Socket resource management.
- Signal handling.

The server also provides a verbose mode that reports information about received requests.

SIGINT handling initiates the shutdown process, including persistence of the current application state. SIGPIPE is ignored by the server to prevent a disconnected TCP connection from terminating the entire process.

These mechanisms contribute to predictable behavior when processing invalid input or encountering communication failures.

## 10. Design Limitations and Further Development

The system was developed to satisfy an academic networking specification and is not intended as a production reservation platform.

The application uses the specified authentication protocol without encrypted transport. A production deployment would require modern credential management and protected communications.

The binary persistence format is closely tied to the application's C data structures and does not provide the portability, transactional guarantees or crash recovery of a dedicated database.

The server also uses a bounded task queue and shared-state synchronization. These choices simplify the implementation, but introduce trade-offs concerning capacity and concurrent access.

Possible improvements include:

- Protected communication and secure credential storage.
- A portable and crash-resilient persistence format.
- More complete worker lifecycle management.
- Automated protocol and concurrent reservation testing.
- More granular synchronization where appropriate.

## 11. Team

This project was developed collaboratively by Joana Cardoso and Francisco Silva.

The repository preserves the history of the team's source code contributions.

## My Contributions

My contributions covered both client-side communication and server-side implementation.

In particular, I contributed to:

- The initial TCP communication infrastructure of the client.
- Implementation of the client-side event creation and closure operations, including argument parsing and response handling.
- The initial server architecture, socket setup and event loop.
- Integration of TCP and UDP request processing into the concurrent server architecture.
- Server-side login, event listing and reservation listing operations.
- Database operations required to support request processing.
- Signal handling and coordination of server shutdown.
- Technical documentation and improvements to the readability of client and server code.

These contributions provided practical experience across the communication, concurrency and application layers of a networked system.
