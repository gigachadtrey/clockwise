#!/usr/bin/env python3
"""Tiny local server for the Clockwise web files (adds the CORS header other websites need).
Run it in the folder that holds clockwise.js and clockwise.wasm:   python3 serve.py      (port 8765, only on this computer)"""
import http.server, socketserver, sys
class H(http.server.SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Private-Network", "true")
        self.send_header("Cache-Control", "no-cache")
        super().end_headers()
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm", ".js": "text/javascript"}
port = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
with socketserver.TCPServer(("127.0.0.1", port), H) as s:
    print(f"Serving on http://localhost:{port}/   (demo page: http://localhost:{port}/demo.html)   Ctrl+C to stop")
    s.serve_forever()
