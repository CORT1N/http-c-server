# HTTP C Server 🌐

A simple multithreaded HTTP/1.1 static file server written in C.

This project serves files from a configurable web root folder (default: `./www`) and currently only supports `GET` requests.

## 🧰 Requirements

- GCC
- A Unix-like environment (tested on macOS/Linux)
- Make

## 🔨 Build

Compile the server binary:

```bash
make
```

This produces the executable `./http_c_server`

## ▶️ Run

Run the server using the Make target:

```bash
make run
```

Or run the binary directly:

```bash
./http_c_server
```

By default, the server listens on port 9090.

Open in a browser: [`http://localhost:9090/`](http://localhost:9090)

## 🛠️ Useful Make Targets

- `make`: build the project.
- `make run`: build (if needed) and start the server.
- `make clean`: remove object files and binary.
- `make re`: clean and rebuild.

## ⚙️ Configuration

The server reads `server.conf` at startup.

Available settings:

- `port`: listening TCP port.
- `www_root`: directory used to serve static files.
- `num_workers`: number of worker threads in the pool.
- `clients_per_worker`: maximum simultaneous client sockets tracked by each worker.

Example (and defaults):

```ini
port=9090
www_root=./www
num_workers=4
clients_per_worker=64
```

## Concurrency Model 🧵

This server uses a fixed-size thread pool with round-robin connection dispatching.

How it works:

1. The main thread creates the listening socket and accepts incoming TCP connections.
2. A pool of worker threads is created at startup (`num_workers`).
3. Each worker has a dedicated pipe for receiving new client file descriptors from the main thread.
4. Accepted clients are distributed in round-robin order across workers.
5. Inside each worker, a `select()` loop monitors:
   - its pipe (for newly assigned clients), and
   - all active client sockets currently assigned to that worker.
6. When a client socket is readable, the worker processes one HTTP request and closes the connection.

Why this model:

- Avoids creating one thread per connection.
- Keeps concurrency bounded and predictable.
- Allows each worker to handle multiple sockets via I/O multiplexing (`select`).

🚨 Current behavior note:

- Connections are handled as short-lived request/response sessions (connection closed after response).

## Features

- Supported method: `GET`
- Served content types:
  - `.html`, `.htm` -> `text/html`
  - `.png` -> `image/png`
  - `.jpg`, `.jpeg` -> `image/jpeg`
- Unknown/missing resources return `404 Not Found`.

## 🧪 Quick test

After starting the server:

```bash
curl -i http://localhost:9090/
```

You should receive a `200 OK` response with the content of `www/index.html`.
