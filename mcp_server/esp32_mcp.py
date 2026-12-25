#!/usr/bin/env python3
"""
Zero-dependency stdio MCP bridge for ESP32-S3 Native USB HID + Remote Power.
Forwards JSON-RPC 2.0 MCP messages from stdin/stdout to http://wol.local/mcp.

Usage:
  python esp32_mcp.py
  python esp32_mcp.py --url http://192.168.5.117/mcp
  ESP32_MCP_URL=http://192.168.5.117/mcp python esp32_mcp.py
"""

import argparse
import json
import os
import sys
import urllib.error
import urllib.request


def forward_to_esp32(url: str, raw_body: bytes, timeout: float) -> bytes | None:
    req = urllib.request.Request(
        url,
        data=raw_body,
        headers={
            "Content-Type": "application/json",
            "Accept": "application/json",
        },
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=timeout) as resp:
        if resp.status == 202:
            return None
        return resp.read()


def main() -> None:
    parser = argparse.ArgumentParser(description="ESP32-S3 HID/Power stdio MCP bridge")
    parser.add_argument(
        "--url",
        default=os.environ.get("ESP32_MCP_URL", "http://wol.local/mcp"),
        help="ESP32 Streamable HTTP MCP endpoint (default: http://wol.local/mcp)",
    )
    parser.add_argument("--timeout", type=float, default=15.0)
    args = parser.parse_args()

    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue

        req_id = None
        try:
            parsed = json.loads(line)
            req_id = parsed.get("id")
        except Exception:
            pass

        try:
            reply = forward_to_esp32(args.url, line.encode("utf-8"), args.timeout)
            if reply:
                sys.stdout.write(reply.decode("utf-8").strip() + "\n")
                sys.stdout.flush()
        except Exception as exc:
            if req_id is not None:
                err_resp = {
                    "jsonrpc": "2.0",
                    "id": req_id,
                    "error": {
                        "code": -32000,
                        "message": f"ESP32 MCP request failed ({args.url}): {exc}",
                    },
                }
                sys.stdout.write(json.dumps(err_resp, ensure_ascii=False) + "\n")
                sys.stdout.flush()


if __name__ == "__main__":
    main()
