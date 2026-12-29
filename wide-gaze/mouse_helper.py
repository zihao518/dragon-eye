# Dragon Eye mouse helper: serves cursor position at http://127.0.0.1:8765/mouse
# Run: python mouse_helper.py  (keep window open / minimize)
import ctypes, json
from http.server import BaseHTTPRequestHandler, HTTPServer

class POINT(ctypes.Structure):
    _fields_ = [("x", ctypes.c_long), ("y", ctypes.c_long)]

def cursor():
    p = POINT(); ctypes.windll.user32.GetCursorPos(ctypes.byref(p))
    w = ctypes.windll.user32.GetSystemMetrics(0); h = ctypes.windll.user32.GetSystemMetrics(1)
    return {"x": p.x / max(w,1), "y": p.y / max(h,1)}

class H(BaseHTTPRequestHandler):
    def do_GET(self):
        body = json.dumps(cursor()).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Cache-Control", "no-store")
        self.end_headers(); self.wfile.write(body)
    def log_message(self, *a): pass

print("Dragon Eye mouse helper: http://127.0.0.1:8765/mouse")
HTTPServer(("127.0.0.1", 8765), H).serve_forever()
