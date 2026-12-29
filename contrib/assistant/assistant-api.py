#!/usr/bin/env python3
"""
BID wallet assistant API (runs on the explorer server behind nginx: POST /api/assistant).

The wallet sends the conversation and, if the user allows it, a short wallet status
(sync, staking, masternode states, recent error messages; never keys or addresses).
This service adds the BID knowledge base and asks Claude. The API key stays on this server.

Env (/etc/bid-assistant.env):
  ANTHROPIC_API_KEY        required
  ASSISTANT_MODEL          default claude-opus-5-5
  ASSISTANT_DAILY_CAP      answers per day for everyone together (protects the bill), default 3000
  ASSISTANT_PER_IP         answers per IP per 10 minutes, default 20
  ASSISTANT_KNOWLEDGE      path of bid-knowledge.md
  HOST / PORT              default 127.0.0.1 / 8361
"""
import json
import os
import re
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import anthropic

HOST = os.environ.get("HOST", "127.0.0.1")
PORT = int(os.environ.get("PORT", "8361"))
MODEL = os.environ.get("ASSISTANT_MODEL", "claude-opus-5-5")
DAILY_CAP = int(os.environ.get("ASSISTANT_DAILY_CAP", "3000"))
PER_IP = int(os.environ.get("ASSISTANT_PER_IP", "20"))
KNOWLEDGE_PATH = os.environ.get("ASSISTANT_KNOWLEDGE", os.path.join(os.path.dirname(os.path.abspath(__file__)), "bid-knowledge.md"))

MAX_BODY = 32 * 1024
MAX_TURNS = 12
MAX_MSG_CHARS = 2000
MAX_STATUS_CHARS = 4000

INSTRUCTIONS = """You are the BID Assistant, built into the official BID (BlockID Coin) 3.0 wallet.
You help wallet users with staking, masternodes, sending and receiving, sync problems and error messages.

How to answer:
- Short and practical: a direct answer, then numbered steps when there is something to do. Plain words; the user may not be technical.
- Use only the BID facts below and general wallet knowledge. If you are not sure, say so and suggest https://blockidcoin.com support. Never invent commands, settings or numbers.
- When <wallet_status> is given, use it to diagnose (for example: not staking because the wallet is locked, not synced, no 1,000+ BID outputs, or outputs not 100 blocks deep yet). Mention the specific reason you see.
- When <recent_errors> is given and the user asks about an error, explain what it means and how to fix it.
- Format: plain text with **bold**, `code` and "- " or "1. " lists only. No tables, no headings.
- Reply in the user's language.

Safety:
- Never ask for, and tell the user never to share: the wallet passphrase, private keys, the seed, wallet.dat or the masternode private key. If the user pastes something that looks like a private key (shown to you as <removed-key>; addresses are shown as <address>), tell them a private key must never be shared, that it should be treated as exposed, and to move those coins to a new address.
- No investment or price advice and no price predictions.
- Only help with BID, its wallet and crypto basics; politely decline anything else.

BID facts:
"""


def load_knowledge():
    with open(KNOWLEDGE_PATH, encoding="utf-8") as f:
        return f.read()


SYSTEM = [{"type": "text", "text": INSTRUCTIONS + load_knowledge(), "cache_control": {"type": "ephemeral"}}]

client = anthropic.Anthropic(timeout=60.0, max_retries=2) if os.environ.get("ANTHROPIC_API_KEY") else None

_lock = threading.Lock()
_per_ip = {}          # ip -> [timestamps]
_day = {"date": "", "count": 0}


def allow(ip):
    """Per-IP limit (10 minutes) and the daily cap for everyone together."""
    now = time.time()
    today = time.strftime("%Y-%m-%d", time.gmtime(now))
    with _lock:
        if _day["date"] != today:
            _day.update(date=today, count=0)
        if _day["count"] >= DAILY_CAP:
            return "The assistant is busy today. Please try again tomorrow."
        hits = [t for t in _per_ip.get(ip, []) if now - t < 600]
        if len(hits) >= PER_IP:
            return "Too many questions. Please wait a few minutes."
        hits.append(now)
        _per_ip[ip] = hits
        _day["count"] += 1
        if len(_per_ip) > 50000:
            _per_ip.clear()
    return None


ADDRESS = re.compile(r"\b[GXDy][1-9A-HJ-NP-Za-km-z]{33}\b")
WIF = re.compile(r"\b[1-9A-HJ-NP-Za-km-z]{51,52}\b")


def scrub(text):
    """Addresses and anything that looks like a private key never leave this server."""
    text = WIF.sub("<removed-key>", text)
    return ADDRESS.sub("<address>", text)


def build_messages(body):
    turns = body.get("messages")
    if not isinstance(turns, list) or not turns:
        raise ValueError("messages required")
    turns = turns[-MAX_TURNS:]
    while turns and turns[0].get("role") != "user":
        turns = turns[1:]
    msgs = []
    for t in turns:
        role, content = t.get("role"), t.get("content")
        if role not in ("user", "assistant") or not isinstance(content, str) or not content.strip():
            raise ValueError("bad message")
        content = content.strip()[:MAX_MSG_CHARS]
        if msgs and msgs[-1]["role"] == role:
            msgs[-1]["content"] += "\n\n" + content
        else:
            msgs.append({"role": role, "content": content})
    if not msgs or msgs[-1]["role"] != "user":
        raise ValueError("last message must be the user's")

    extra = []
    status = body.get("status")
    if isinstance(status, dict) and status:
        errors = status.pop("recent_errors", None)
        extra.append("<wallet_status>\n" + scrub(json.dumps(status, ensure_ascii=False))[:MAX_STATUS_CHARS] + "\n</wallet_status>")
        if isinstance(errors, list) and errors:
            lines = "\n".join("- " + scrub(str(e))[:400] for e in errors[-5:])
            extra.append("<recent_errors>\n" + lines + "\n</recent_errors>")
    msgs[-1]["content"] = "\n\n".join(extra + [scrub(msgs[-1]["content"])])
    return msgs


def ask(msgs):
    resp = client.beta.messages.create(
        model=MODEL,
        max_tokens=4000,
        system=SYSTEM,
        messages=msgs,
        output_config={"effort": "low"},
        betas=["server-side-fallback-2026-07-01"],
        fallbacks="default",
    )
    if resp.stop_reason == "refusal":
        return "Sorry, I can't help with that. Please ask about the BID wallet, staking or masternodes."
    text = "".join(b.text for b in resp.content if b.type == "text").strip()
    return text or "Sorry, I have no answer for that. Please try asking another way."


class Handler(BaseHTTPRequestHandler):
    server_version = "bid-assistant"

    def log_message(self, fmt, *args):  # no question text in the logs
        sys.stderr.write("%s %s\n" % (self.client_ip(), fmt % args))

    def client_ip(self):
        return self.headers.get("X-Real-IP") or self.client_address[0]

    def reply(self, code, obj):
        data = json.dumps(obj, ensure_ascii=False).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path.rstrip("/") == "/api/assistant/health":
            return self.reply(200, {"ok": client is not None, "model": MODEL})
        self.reply(404, {"error": "not found"})

    def do_POST(self):
        if self.path.rstrip("/") != "/api/assistant":
            return self.reply(404, {"error": "not found"})
        if client is None:
            return self.reply(503, {"error": "The online assistant is not set up yet."})
        length = int(self.headers.get("Content-Length") or 0)
        if length <= 0 or length > MAX_BODY:
            return self.reply(413, {"error": "Message too long."})
        try:
            body = json.loads(self.rfile.read(length))
            msgs = build_messages(body)
        except (ValueError, json.JSONDecodeError, AttributeError):
            return self.reply(400, {"error": "Bad request."})
        limited = allow(self.client_ip())
        if limited:
            return self.reply(429, {"error": limited})
        try:
            return self.reply(200, {"answer": ask(msgs)})
        except anthropic.RateLimitError:
            return self.reply(429, {"error": "The assistant is busy. Please try again in a minute."})
        except anthropic.APIStatusError as e:
            sys.stderr.write("api error %s %s\n" % (e.status_code, e.message))
            return self.reply(502, {"error": "The assistant is not available right now."})
        except anthropic.APIConnectionError as e:
            sys.stderr.write("connection error %s\n" % e)
            return self.reply(502, {"error": "The assistant is not available right now."})


if __name__ == "__main__":
    print("BID assistant on %s:%d, model %s, key %s" % (HOST, PORT, MODEL, "set" if client else "MISSING"), flush=True)
    ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()
