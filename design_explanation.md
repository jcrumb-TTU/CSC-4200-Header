This document was written using chatGPT
---

# ✅ `design_explanation.md`

```markdown
# Design Explanation – TCP Header Simulation Project

## 🧱 Custom Header Structure

Each message sent by the client begins with a **14-byte binary header**, followed by a variable-length payload.

### Header Fields:

| Field        | Size (bytes) | Description                           |
|--------------|--------------|---------------------------------------|
| src_port     | 2            | Port used by the client               |
| dest_port    | 2            | Port the server is listening on       |
| seq_no       | 4            | Sequence number for tracking          |
| ack_flag     | 1            | Acknowledgment indicator (0/1)        |
| syn_flag     | 1            | Synchronization/start indicator (0/1) |
| fin_flag     | 1            | Termination indicator (0/1)           |
| payload_size | 2            | Number of bytes in the message payload|
| checksum     | 1            | Sum of the first 13 bytes (mod 256)   |

---

## 🔍 Server-Side Parsing and Response Logic

The server is implemented using TCP sockets and performs the following:

### Parsing:

1. Reads the full 14-byte header from the client.
2. Verifies:
   - Header length is valid
   - Checksum matches
   - Flags are all 0 or 1
   - Payload size is within a safe range

### Processing:

- If checksum fails, the message is dropped and the client is disconnected.
- Otherwise, the header is parsed, and the server responds with:
  - `"SYN received – connection initiated"` if `SYN == 1`
  - `"ACK received – message acknowledged"` if `ACK == 1`
  - `"FIN received – connection closing"` if `FIN == 1`
  - `"Data received – payload length: X"` if all flags are 0

---

## 🛑 Error Handling & Design Decisions

### Error Cases Handled:

- Malformed headers (e.g., too short, bad flag values)
- Unexpected or oversized payloads
- Failed checksum verification
- Client disconnections or partial transmissions

### Design Justifications:

- ✅ Using a **fixed-size binary header** simplifies parsing and simulates TCP behavior.
- ✅ Validating input on both client and server sides ensures safety and robustness.
- ✅ Using `htons()` and `ntohs()` ensures cross-platform byte-order correctness.
- ✅ A 1-byte checksum provides basic integrity checking with minimal overhead.

---

## 💡 Future Improvements

- Support for multiple concurrent clients (threaded or `select()`-based server)
- Persistent logging to a file (already scaffolded)
- More advanced checksum or CRC
- Header versioning for protocol evolution
