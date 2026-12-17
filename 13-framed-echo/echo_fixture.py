import argparse
import socket
import struct
import time


def receive_exact(conn, size):
    data = bytearray()
    while len(data) < size:
        chunk = conn.recv(size - len(data))
        if not chunk:
            raise EOFError("client closed before the frame was complete")
        data.extend(chunk)
    return bytes(data)


def serve(conn):
    conn.settimeout(5)
    conn.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    while True:
        header = receive_exact(conn, 4)
        size, = struct.unpack("!I", header)
        if size > 4096:
            raise ValueError("frame exceeds 4096 bytes")
        body = receive_exact(conn, size)
        conn.sendall(header[:1])
        time.sleep(0.01)
        conn.sendall(header[1:] + body[:1])
        if len(body) > 1:
            time.sleep(0.01)
            conn.sendall(body[1:])
        if size == 0:
            return


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("port", type=int, nargs="?", default=18085)
    args = parser.parse_args()
    with socket.socket() as listener:
        listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        listener.bind(("127.0.0.1", args.port))
        listener.listen(1)
        print(f"Listening on 127.0.0.1:{listener.getsockname()[1]}", flush=True)
        conn, _ = listener.accept()
        with conn:
            serve(conn)


if __name__ == "__main__":
    main()
