# TCP-Socket-Applications

A collection of high-performance, multithreaded network programming applications developed using raw TCP sockets and low-level networking APIs in C++ and Python. 

> 🎓 **Academic Project:** These applications were developed as mini-projects for the **Computer Networks** course during my university studies to demonstrate practical understanding of network layers, socket programming, and protocol design.

---

## 📂 Repository Structure

```text
TCP-Socket-Applications/
├── README.md                    # Main documentation
├── Multi-Client-C2-RAT/         # Project 1: Command & Control System (C++)
│   ├── client.cpp               # RAT Agent / Target machine client
│   └── server.cpp               # C2 Server / Multi-threaded Controller
└── HTTP-Proxy-TCP-Bridge/       # Project 2: Network Utilities (Python)
    ├── http_proxy.py            # HTTP Forward Proxy Server
    └── tcp_bridge.py            # Layer 4 TCP Port Forwarder / Tunnel

```

---

## 🛡️ Project 1: Multi-Client C2 RAT (C++)

This project is a **Command and Control (C2)** architecture implemented entirely in C++ using POSIX sockets. It consists of a centralized, multi-threaded server that can asynchronously handle multiple remote client sessions (Agents) simultaneously, execute terminal commands, and perform binary file transfers.

### Key Architectural Features

* **Asynchronous Connection Handling:** The server utilizes C++ `<thread>` to listen for and accept inbound client connections in a non-blocking background thread, keeping the primary terminal interface interactive.
* **Custom Application-Layer Protocol:** Employs a structured, stateful control protocol to prevent buffer collision and byte-stream overlapping.
* **Remote Shell Execution:** Executes raw shell commands on the client machine using POSIX `popen()`, streams stdout/stderr back in chunks, and signals completion using a custom `EOC` (End of Command) flag.
* **Binary File I/O (Upload/Download):** Supports transferring non-text binary assets (executables, images, zip files) across socket streams by buffering chunks in raw byte-arrays (`"rb"` and `"wb"` modes) terminated by an `EOF` boundary.

### Application-Layer Protocol Specifications

| Command Sent by Server | Client ACK Response | Action & State Change |
| --- | --- | --- |
| `SERVER-SESSION` | `CLIENT-SESSION` | Transitions the target client into an active, interactive shell session. |
| `SERVER-END` | `CLIENT-END` | Gracefully closes the active session and returns both parties to idle/listening. |
| `SERVER-DOWNLOAD` | `CLIENT-DOWNLOAD` | Instructs the client to transmit a requested file's raw binary stream. |
| `SERVER-UPLOAD` | `CLIENT-UPLOAD` | Signals the client to open a local file descriptor and write incoming socket bytes. |
| `SERVER-CLOSE` | `CLIENT-CLOSE` | Commands the client process to terminate gracefully and free its socket descriptors. |

### Compilation & Usage (Linux)

Compile both components using standard GCC with C++11 and POSIX Threading support:

```bash
# Compile the C2 Server
g++ -std=c++11 Multi-Client-C2-RAT/server.cpp -o server -lpthread

# Compile the Target Agent (Client)
g++ -std=c++11 Multi-Client-C2-RAT/client.cpp -o client

# Launch the Server (listens on Port 65432)
./server

# Launch the Client (connects to configured Server IP)
./client

```

---

## 🌐 Project 2: HTTP Proxy & TCP Bridge (Python)

A collection of lightweight network layer utilities written in Python using low-level `socket` and `select` modules to route, forward, and proxy network traffic.

### 1. HTTP Forward Proxy (`http_proxy.py`)

A multithreaded **HTTP Forward Proxy** that intercepts client-side HTTP requests, parses the Host headers, establishes a connection to the destination server, relays requests, and streams back responses.

* **Scapy Integration:** Built-in capability to analyze raw payloads or inject raw TCP/IP packets directly into the stream.
* **Usage:**
```bash
python3 HTTP-Proxy-TCP-Bridge/http_proxy.py

```



### 2. TCP Bridge / Tunnel (`tcp_bridge.py`)

A low-latency port-forwarding bridge that creates a bi-directional stream-tunnel between two distinct socket endpoints. Any raw byte sequence received on a specified local port is instantly pumped into a remote IP and destination port.

* **I/O Multiplexing:** Uses the POSIX `select.select()` system call to monitor active socket descriptors simultaneously without polling overhead.
* **Usage:**
```bash
python3 HTTP-Proxy-TCP-Bridge/tcp_bridge.py

```



---

## 🧠 Core Engineering & Network Concepts Covered

* **Layer 4 Socket Programming:** Standard API lifecycle (`socket`, `bind`, `listen`, `accept`, `connect`, `send`/`recv`).
* **I/O Multiplexing & Non-blocking I/O:** Handled via Python's `select` and POSIX threading models.
* **Stateful Protocol Design:** Custom framing of messages, end-of-file markers (`EOF`), and end-of-command markers (`EOC`).
* **Concurrent Server Architecture:** Multithreaded request dispatching to maintain persistent, non-blocking network streams.

```

```