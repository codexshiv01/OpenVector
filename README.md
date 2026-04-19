# MTA Protocol via Correlated Oblivious Transfer (COT)

A TCP client-server system that converts multiplicative shares to additive shares using the MTA (Multiplicative-to-Additive) protocol with Correlated Oblivious Transfer (COT), based on the DKLs18 threshold ECDSA construction.

## Architecture

```
Server (C++)                                Client (TypeScript)
├── Boost.Asio (TCP)                        ├── net module (TCP)
├── trezor-crypto (secp256k1)               ├── crypto module (secp256k1)
├── nanopb (protobuf)                       ├── protobufjs (protobuf)
│                                           │
├── COT Sender                              ├── COT Receiver
│   ├── Pick random a, send A=a·G           │   ├── Receive A
│   ├── Receive B from receiver             │   ├── Pick r, compute B based on choice bit
│   ├── Derive k0=H(a·B), k1=H(a·(B-A))    │   ├── Send B
│   ├── Encrypt m0,m1 with k0,k1            │   ├── Derive k_choice=H(r·A)
│   └── Output sender share t_S             │   ├── Decrypt chosen message
│                                           │   └── Output receiver share t_R
├── MTA Protocol                            ├── MTA Protocol
│   └── Run 256 COT with α_i = a·2^i       │   └── Run 256 COT with bits of b
│                                           │
└── Result: α (additive share)              └── Result: β (additive share)
                                            
            α + β ≡ a · b  (mod q)
```

## Protocol Overview

### COT (Correlated Oblivious Transfer)

Based on the Chou-Orlandi Simplest OT protocol over secp256k1:

1. **Sender** picks random `a ∈ Z_q`, sends `A = a·G` to Receiver
2. **Receiver** (with choice bit `b`) picks random `r`, computes:
   - `b=0`: `B = r·G`
   - `b=1`: `B = A + r·G`
3. **Sender** derives keys: `k0 = SHA256(a·B)`, `k1 = SHA256(a·(B-A))`
4. **Sender** picks random `t_S`, encrypts: `c0 = (-t_S) ⊕ k0`, `c1 = (α-t_S) ⊕ k1`
5. **Receiver** derives `k_choice = SHA256(r·A)`, decrypts `t_R = c_choice ⊕ k_choice`
6. Result: `t_S + t_R = b·α (mod q)`

### MTA (Multiplicative-to-Additive)

Converts multiplicative shares `(a, b)` where `a` is held by server and `b` by client into additive shares `(α, β)` such that `α + β = a·b (mod q)`:

1. Client decomposes `b` into 256 bits: `b = Σ b_i · 2^i`
2. For each bit `i` (0..255):
   - Server's COT input: `α_i = a · 2^i mod q`
   - Client's COT choice: bit `b_i`
   - Run COT → server gets `t_S_i`, client gets `t_R_i`
3. Server: `α = Σ t_S_i mod q`
4. Client: `β = Σ t_R_i mod q`
5. Verification: `α + β = a · b (mod q)`

## Project Structure

```
openvector/
├── proto/
│   ├── mta.proto              # Protobuf message definitions
│   └── mta.options            # nanopb options (fixed-size byte fields)
├── server/                    # C++ server
│   ├── CMakeLists.txt
│   ├── generated/             # nanopb generated code
│   │   ├── mta.pb.h
│   │   └── mta.pb.c
│   ├── src/
│   │   ├── main.cpp           # Entry point
│   │   ├── crypto_utils.hpp/cpp   # secp256k1 operations via trezor-crypto
│   │   ├── cot.hpp/cpp        # COT sender implementation
│   │   ├── mta.hpp/cpp        # MTA protocol (sender side)
│   │   └── tcp_server.hpp/cpp # Boost.Asio TCP server
│   └── third_party/
│       ├── trezor-crypto/     # secp256k1 crypto library
│       ├── nanopb/            # Protocol Buffers for C
│       └── boost_1_86_0/      # Boost headers (Asio)
├── client/                    # TypeScript client
│   ├── package.json
│   ├── tsconfig.json
│   └── src/
│       ├── index.ts           # Entry point
│       ├── crypto-utils.ts    # secp256k1 operations via crypto module
│       ├── cot.ts             # COT receiver implementation
│       ├── mta.ts             # MTA protocol (receiver side)
│       └── tcp-client.ts      # TCP client using net module
└── README.md
```

## Tech Stack

| Component | Server (C++) | Client (TypeScript) |
|-----------|-------------|-------------------|
| Crypto | trezor-crypto (secp256k1) | Node.js crypto module |
| Networking | Boost.Asio | Node.js net module |
| Protobuf | nanopb | protobufjs |
| Curve | secp256k1 (32-byte scalars) | secp256k1 (32-byte scalars) |

## Build Instructions

### Prerequisites

- **Server**: CMake ≥ 3.10, GCC ≥ 10 (MinGW-w64 on Windows), Boost ≥ 1.74, Python 3 (for nanopb generator)
- **Client**: Node.js ≥ 16, npm

### Server Build

```bash
# Clone third-party dependencies (if not present)
cd server/third_party
git clone --depth 1 https://github.com/trezor/trezor-crypto.git
git clone --depth 1 https://github.com/nanopb/nanopb.git

# Download and extract Boost headers
# (Boost.Asio is header-only, no library build needed)
curl -L -o boost.zip https://archives.boost.io/release/1.86.0/source/boost_1_86_0.zip
unzip boost.zip -d server/third_party/

# Generate nanopb code (if not present)
pip install grpcio-tools
python server/third_party/nanopb/generator/nanopb_generator.py \
  -I proto -D server/generated proto/mta.proto

# Build with CMake
cd server
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
cmake --build .
```

### Client Build

```bash
cd client
npm install
```

## Running

1. **Start the server** (Terminal 1):
```bash
cd server/build
./mta_server.exe
```

2. **Start the client** (Terminal 2):
```bash
cd client
npx ts-node src/index.ts
```

### Expected Output

**Server:**
```
=== MTA Server ===
Multiplicative share a: 0x<64 hex chars>

[Server] Waiting for client on port 9876...
[Server] Client connected.
Server additive share (alpha): 0x<64 hex chars>
Client additive share (beta):  0x<64 hex chars>

=== Verification ===
a     = 0x<64 hex chars>
b     = 0x<64 hex chars>
a * b = 0x<64 hex chars>
alpha + beta = 0x<64 hex chars>

[SUCCESS] Verification passed: alpha + beta == a * b (mod q)
```

**Client:**
```
=== MTA Client ===
Multiplicative share b: 0x<64 hex chars>

[Client] Connected to 127.0.0.1:9876
Client additive share (beta):  0x<64 hex chars>
Server additive share (alpha): 0x<64 hex chars>
alpha + beta =                 0x<64 hex chars>

=== Verification ===
b     = 0x<64 hex chars>
alpha + beta = 0x<64 hex chars>

Protocol completed.
```

## Protocol Messages (Protobuf)

```protobuf
message Envelope {
    oneof payload {
        MTAInit mta_init = 1;           // Server → Client: bit count
        OTSetup ot_setup = 2;           // Sender → Receiver: public point A
        OTResponse ot_response = 3;     // Receiver → Sender: public point B
        OTEncryptedPayload ot_encrypted = 4; // Sender → Receiver: c0, c1
        MTAComplete mta_complete = 5;   // Completion confirmation
    }
}
```

## Cryptographic Details

- **Curve**: secp256k1 (order q = 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141)
- **Scalars**: 32-byte random integers in Z_q
- **Point format**: Uncompressed (65 bytes: 0x04 || x || y)
- **Key derivation**: SHA-256 hash of uncompressed EC point
- **Message encryption**: XOR with derived key (one-time pad)

## References

- [DKLs18] Doerner, Kondi, Lee, shelat. "Secure Two-party Threshold ECDSA from ECDSA Assumptions." IEEE S&P 2018.
- [Chou-Orlandi] "The Simplest Protocol for Oblivious Transfer." LATINCRYPT 2015.
- [trezor-crypto](https://github.com/trezor/trezor-crypto)
- [nanopb](https://github.com/nanopb/nanopb)
- [protobufjs](https://www.npmjs.com/package/protobufjs)
- [Boost.Asio](https://www.boost.org/doc/libs/release/doc/html/boost_asio.html)
