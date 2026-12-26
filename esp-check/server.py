"""Loopback-only static pages for the browser simulator."""
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
import os
ROOT=Path(__file__).resolve().parents[1]/'downloads'
lang={'EN':'EN','DE':'DE'}[os.environ.get('LANGUAGE_SKY','DE')]
Server=ThreadingHTTPServer
class Page(BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def do_GET(self):
        names={'/setup':'Setup.html','/v04':f'Update-{lang}.html','/v04-zurueck':f'Restore-0.4-{lang}.html'}
        path=self.path.split('?',1)[0]
        if path not in names:
            self.send_error(404)
            return
        body=(ROOT/names[path]).read_bytes()
        self.send_response(200)
        self.send_header('Content-Type','text/html; charset=utf-8')
        self.send_header('Content-Length',str(len(body)))
        self.send_header('Cache-Control','no-store')
        self.send_header('Permissions-Policy','serial=(self)')
        self.end_headers()
        self.wfile.write(body)
