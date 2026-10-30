#!/usr/bin/env python3
"""
C5 - demonstration gateway (server side of the client-server example).

A faithful, self-contained model of the legacy sensor gateway. It listens for
JSON requests, enforces the same (flawed) weak-key check as the brief, and
returns an authentication token computed with Algorithm 2. The embedded key K1
is secret to the server; the client never learns it except through the flaw.

Run:
    python gateway_server.py --host 127.0.0.1 --port 8080 [--k1 <16 hex>]

If --k1 is omitted a fresh random 64-bit key is generated so that a recovery
run genuinely has nothing to go on but the protocol.

Protocol (one JSON object per line):
    request : {"op":"authenticate","message":<16 hex>,"transport_key":<16 hex>}
    reply   : {"op":"authenticate","token":<16 hex>,"sid":"53454e534f522d31"}
    error   : {"op":"authenticate","error":"<reason>"}
"""

import argparse
import json
import os
import socketserver

from legacy_auth import SID, authenticate, is_blacklisted


class GatewayHandler(socketserver.StreamRequestHandler):
    def handle(self):
        for raw in self.rfile:
            line = raw.decode(errors="replace").strip()
            if not line:
                continue
            try:
                req = json.loads(line)
            except json.JSONDecodeError:
                self._send({"error": "malformed JSON"})
                continue
            self._handle_request(req)

    def _handle_request(self, req):
        if req.get("op") != "authenticate":
            self._send({"error": "unknown op"})
            return
        try:
            m = bytes.fromhex(req["message"])
            k2 = bytes.fromhex(req["transport_key"])
        except (KeyError, ValueError):
            self._send({"error": "message and transport_key must be 8-byte hex"})
            return
        if len(m) != 8 or len(k2) != 8:
            self._send({"error": "message and transport_key must be 8 bytes"})
            return
        if is_blacklisted(k2):
            # Same refusal the real gateway performs at line 1.
            self._send({"error": "transport_key rejected: known DES weak key"})
            return
        token = authenticate(m, k2, self.server.k1, enforce_weak_check=False)
        self._send({"token": token.hex(), "sid": SID.hex()})

    def _send(self, obj):
        obj = {"op": "authenticate", **obj}
        self.wfile.write((json.dumps(obj) + "\n").encode())


class Gateway(socketserver.ThreadingTCPServer):
    allow_reuse_address = True

    def __init__(self, addr, k1):
        super().__init__(addr, GatewayHandler)
        self.k1 = k1


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--host", default="127.0.0.1")
    p.add_argument("--port", type=int, default=8080)
    p.add_argument("--k1", help="16-hex secret embedded key (default: random)")
    args = p.parse_args()

    k1 = bytes.fromhex(args.k1) if args.k1 else os.urandom(8)
    srv = Gateway((args.host, args.port), k1)
    print(f"gateway listening on {args.host}:{args.port}")
    print(f"banner: DES-AUTH-2026   SID={SID.hex()} ({SID.decode()})")
    print("embedded key K1 is secret (operator-only):", k1.hex())
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
