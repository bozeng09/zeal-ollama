# Copyright (C) Zeal Ollama contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Run in zeal-dev after starting the desktop and pulling the model."""
import json
import os
import re
import struct
from urllib.request import Request, urlopen

import websocket


with urlopen("http://127.0.0.1:6080/vnc.html", timeout=5) as response:
    assert b"noVNC" in response.read()
ws = websocket.create_connection(
    "ws://127.0.0.1:6080/websockify", subprotocols=["binary"], timeout=5
)
try:
    assert ws.recv().startswith(b"RFB 003.008")
    ws.send_binary(b"RFB 003.008\n")
    assert 1 in ws.recv()[1:]
    ws.send_binary(b"\x01")
    assert ws.recv() == bytes(4)
    ws.send_binary(b"\x01")
    width, height = struct.unpack(">HH", ws.recv()[:4])
    assert width and height
    print(f"noVNC {width}×{height}")
finally:
    ws.close()

body = {
    "model": os.environ["OLLAMA_MODEL"],
    "stream": False,
    "think": False,
    "format": {
        "type": "object",
        "properties": {"translation": {"type": "string"}},
        "required": ["translation"],
    },
    "options": {"temperature": 0.1, "num_predict": 128},
    "messages": [
        {"role": "system", "content": "Translate technical English to Simplified Chinese. Return the translation in the translation field of a JSON object."},
        {"role": "user", "content": "Returns the number of elements in the container."},
    ],
}
request = Request(
    os.environ["OLLAMA_URL"].rstrip("/") + "/api/chat",
    data=json.dumps(body).encode(),
    headers={"Content-Type": "application/json"},
)
with urlopen(request, timeout=120) as response:
    data = json.load(response)
result = json.loads(data["message"]["content"])["translation"]
assert re.search("[一-鿿]", result), result
print(data["model"], result)
