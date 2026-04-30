# Sliding Window File Transfer

A UDP-based file download client implementing a sliding window protocol with retransmission, written in C.

University project for **Computer Networks** course.

## How it works

The client downloads a file from a server by requesting 1000-byte chunks over UDP using a `GET <start> <length>` text protocol. It maintains a sliding window of up to 1500 in-flight requests at a time. Chunks that are not acknowledged within 500 ms are automatically re-requested. Received chunks are buffered and flushed to disk in order as soon as the leading edge of the window is filled.

**Features:**
- sliding window with ring buffer (`WINDOW_SIZE = 1500` slots)
- per-slot retransmission timeout (500 ms)
- out-of-order chunk buffering, in-order file writes
- sender verification (ignores packets from unexpected sources)

## Build & run

```bash
make
./transport <server_ip> <server_port> <output_file> <file_size>
```

Example:
```bash
./transport 192.168.1.1 12345 output.bin 1048576
```

The server binaries for testing are included in `server/`.

## Structure

| File | Contents |
|------|----------|
| `main.c` | main loop: fill window, send requests, receive, flush |
| `window.c` | sliding window logic, packet parsing, chunk buffering |
| `net.c` | UDP send/receive wrappers using `poll` |
| `helper.c` | argument parsing and error-checking utilities |
