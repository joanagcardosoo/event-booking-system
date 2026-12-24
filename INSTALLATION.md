# Installation and Usage

## Requirements

- Linux or Windows Subsystem for Linux (WSL)
- GCC
- GNU Make
- POSIX threads support

On Ubuntu, the required development tools can be installed with:

```bash
sudo apt install build-essential
```

## Build

From the repository root:

```bash
make
```

To rebuild from scratch:

```bash
make clean
make
```

The build produces:

- `server/ES`: Event Reservation Server.
- `client/user`: Interactive client application.

## Running the Server

Open a terminal from the repository root:

```bash
cd server
./ES -p 59000 -v
```

The server accepts:

- `-p`: Server port.
- `-v`: Enable verbose request logging.

Runtime state and event description files are stored relative to the server's working directory.

## Running the Client

Open a second terminal from the repository root:

```bash
cd client
./user -n 127.0.0.1 -p 59000
```

The client accepts:

- `-n`: Server address.
- `-p`: Server port.

Additional client instances can be started using the same address and port.

## Client Commands

| Command | Description |
|---|---|
| login | Register or authenticate a user |
| logout | Log out |
| unregister | Remove a registration |
| changePass | Change a password |
| create | Create an event |
| close | Close an event |
| list | List events |
| show | Display event details and download its description |
| reserve | Reserve seats |
| myevents / mye | List owned events |
| myreservations / myr | List personal reservations |
| help | Display command assistance |
| whoami | Display current user information |
| exit | Exit the client |

## Suggested Local Verification

Use synthetic user identities and disposable passwords in the local demonstration environment.

1. Start the server and two client instances.
2. Register a user and create an event with a future date.
3. List the event from another client.
4. Reserve seats and verify that the remaining capacity changes accordingly.
5. Retrieve the event description file.
6. Verify that invalid reservations are rejected.
7. Close the event using the owner's client.
8. Verify that the closed event no longer accepts reservations.
9. Stop the server normally and restart it to check persistence.

The application implements an educational protocol without encrypted transport. Do not use real credentials or expose the demonstration server to untrusted networks.

## Automated Smoke Test

A local integration test is available in `tests/smoke.sh`.

Run it from the repository root:

    bash tests/smoke.sh

The test starts an isolated server using temporary directories and synthetic
user accounts. It verifies nine aspects of the application, including event
creation, reservations, event closure, persistent state and file integrity.

Test logs are retained in a temporary directory for inspection.
