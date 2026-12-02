import argparse
import json
import socket
import struct
import time


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="UDP sequence packet sender")
    parser.add_argument("--host", default="127.0.0.1", help="Destination IP/host")
    parser.add_argument("--port", type=int, required=True, help="Destination UDP port")
    parser.add_argument("--count", type=int, required=True, help="Number of packets to send")
    parser.add_argument(
        "--rate",
        type=float,
        default=0.0,
        help="Target packets per second (0 = as fast as possible)",
    )
    return parser.parse_args()


def send_packets(host: str, port: int, count: int, rate: float) -> int:
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sent = 0
    try:
        start = time.perf_counter()
        while sent < count:
            payload = struct.pack("<I", sent)
            sock.sendto(payload, (host, port))
            sent += 1

            if rate > 0:
                target_elapsed = sent / rate
                now = time.perf_counter()
                remaining = target_elapsed - (now - start)
                # Sleep only for larger gaps to avoid oversleeping at high rates
                if remaining > 0.002:
                    time.sleep(remaining - 0.001)
    finally:
        sock.close()
    return sent


def main() -> None:
    args = parse_args()
    sent = send_packets(args.host, args.port, args.count, args.rate)
    print(json.dumps({"sent": sent}))


if __name__ == "__main__":
    main()