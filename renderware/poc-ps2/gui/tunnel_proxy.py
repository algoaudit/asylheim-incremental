#!/usr/bin/env python3
"""Schutz-Vorschaltserver fuer den HTTPS-Tunnel zur GUI (Port 4174).

Der Tunnel (cloudflared) zeigt nur auf diesen Server (Standard 4175),
nie direkt auf die GUI. Ohne gueltigen Schluessel kommt nur eine
Sperr-Meldung, kein GUI-Inhalt.

Schluessel: Umgebungsvariable TUNNEL_TOKEN, sonst Datei .tunnel_token
neben dieser Datei (wird beim ersten Start zufaellig erzeugt, 0600).
Oeffnen:  https://<tunne-link>/?k=<schluessel>
Danach setzt der Server ein HttpOnly-Cookie und leitet auf / um.
Start:  python3 tunnel_proxy.py   (Port per TUNNEL_PORT, Standard 4175)
"""
import hmac
import http.client
import os
import secrets
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qsl, urlencode, urlsplit, urlunsplit

HERE = Path(__file__).resolve().parent
TOKEN_FILE = HERE / ".tunnel_token"
BACKEND = ("127.0.0.1", int(os.environ.get("GUI_PORT", "4174")))
COOKIE = "asylheim_gui"
HOP = {"connection", "proxy-connection", "keep-alive", "te", "trailer",
       "transfer-encoding", "upgrade", "host"}


def load_token():
    env = os.environ.get("TUNNEL_TOKEN", "").strip()
    if env:
        return env
    if TOKEN_FILE.exists():
        return TOKEN_FILE.read_text(encoding="utf-8").strip()
    token = secrets.token_hex(24)
    TOKEN_FILE.write_text(token + "\n", encoding="utf-8")
    os.chmod(TOKEN_FILE, 0o600)
    return token


TOKEN = load_token()


def authed(handler):
    raw = handler.headers.get("Cookie", "")
    for part in raw.split(";"):
        part = part.strip()
        if part.startswith(COOKIE + "="):
            return hmac.compare_digest(part[len(COOKIE) + 1:], TOKEN)
    return False


def strip_key(query):
    pairs = [(k, v) for k, v in parse_qsl(query, keep_blank_values=True)
             if k != "k"]
    return urlencode(pairs)


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):
        pass

    def send_body(self, code, body, ctype="text/plain; charset=utf-8",
                  extra=()):
        data = body if isinstance(body, bytes) else body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        for k, v in extra:
            self.send_header(k, v)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(data)

    def handle_auth_or_proxy(self):
        parts = urlsplit(self.path)
        params = dict(parse_qsl(parts.query, keep_blank_values=True))
        key = params.get("k", "")
        if key and hmac.compare_digest(key, TOKEN):
            target = urlunsplit(("", "", parts.path or "/",
                                 strip_key(parts.query), ""))
            cookie = (f"{COOKIE}={TOKEN}; HttpOnly; Secure; "
                      "SameSite=Lax; Path=/; Max-Age=86400")
            self.send_body(302, "Weiterleitung …",
                           extra=(("Location", target),
                                  ("Set-Cookie", cookie)))
            return
        if not authed(self):
            self.send_body(403, "Zugriff gesperrt.\n\n"
                         "Bitte den privaten Link mit Schluessel oeffnen "
                         "(Endung ?k=…).\n")
            return
        self.proxy(parts)

    def proxy(self, parts):
        length = int(self.headers.get("Content-Length", "0") or 0)
        body = self.rfile.read(length) if length else None
        path = urlunsplit(("", "", parts.path or "/", parts.query, ""))
        headers = {k: v for k, v in self.headers.items()
                   if k.lower() not in HOP}
        headers["Host"] = f"{BACKEND[0]}:{BACKEND[1]}"
        try:
            conn = http.client.HTTPConnection(BACKEND[0], BACKEND[1],
                                              timeout=30)
            conn.request(self.command, path, body=body, headers=headers)
            resp = conn.getresponse()
        except Exception as e:
            self.send_body(502, f"GUI lokal nicht erreichbar: {e}")
            return
        self.send_response(resp.status, resp.reason)
        for k, v in resp.getheaders():
            if k.lower() not in HOP and k.lower() != "content-length":
                self.send_header(k, v)
        clen = resp.getheader("Content-Length")
        if clen is not None:
            # Endliche Antwort (Seite, Playlist, Segment): wie bisher
            # komplett durchreichen, jetzt ohne Puffer im Speicher.
            self.send_header("Content-Length", clen)
            self.end_headers()
            if self.command != "HEAD":
                while True:
                    chunk = resp.read(65536)
                    if not chunk:
                        break
                    self.wfile.write(chunk)
                    self.wfile.flush()
        else:
            # Endloser Strom (Live-Strom): als chunked HTTP-Uebertragung
            # laufend weitergeben, niemals komplett puffern.
            self.send_header("Transfer-Encoding", "chunked")
            self.end_headers()
            if self.command != "HEAD":
                try:
                    while True:
                        chunk = resp.read(16384)
                        if not chunk:
                            break
                        self.wfile.write(b"%X\r\n%s\r\n"
                                         % (len(chunk), chunk))
                        self.wfile.flush()
                except (BrokenPipeError, ConnectionResetError):
                    pass
            try:
                self.wfile.write(b"0\r\n\r\n")
                self.wfile.flush()
            except (BrokenPipeError, ConnectionResetError):
                pass
        conn.close()

    do_GET = handle_auth_or_proxy
    do_HEAD = handle_auth_or_proxy
    do_POST = handle_auth_or_proxy
    do_PUT = handle_auth_or_proxy
    do_DELETE = handle_auth_or_proxy


def main():
    port = int(os.environ.get("TUNNEL_PORT", "4175"))
    server = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    print(f"Tunnel-Schutz: http://127.0.0.1:{port}/ (Schluessel noetig)",
          flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
