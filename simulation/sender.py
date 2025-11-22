#!/usr/bin/env python3
"""
Simple Python sender for Linux `vcan0` using raw CAN sockets.
Run with Python 3 on Linux with `vcan0` configured.
"""

import socket
import struct
import time

CAN_FRAME_FMT = "=IB3x8s"  # can_id (uint32), can_dlc (uint8), 3 bytes padding, 8 bytes data


def send_can_frame(ifname: str, can_id: int, data: bytes):
    if len(data) > 8:
        raise ValueError("CAN data too long (max 8 bytes)")
    s = socket.socket(socket.AF_CAN, socket.SOCK_RAW, socket.CAN_RAW)
    s.bind((ifname,))
    dlc = len(data)
    data_padded = data + bytes(8 - dlc)
    frame = struct.pack(CAN_FRAME_FMT, can_id, dlc, data_padded)
    s.send(frame)
    s.close()


if __name__ == '__main__':
    IFNAME = 'vcan0'
    print(f"Sending sample frames on {IFNAME}...\nPress Ctrl-C to stop.")
    try:
        i = 0
        while True:
            payload = bytes([i & 0xFF, (i + 1) & 0xFF, (i + 2) & 0xFF])
            send_can_frame(IFNAME, 0x123, payload)
            print(f"Sent ID=0x123 Data={payload.hex()}")
            i += 1
            time.sleep(1.0)
    except KeyboardInterrupt:
        print("Stopped by user")
