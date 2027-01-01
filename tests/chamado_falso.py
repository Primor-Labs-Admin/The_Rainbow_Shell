"""Recebedor e formulário falsos, só em 127.0.0.1, para tests/chamado_anexo_prova.sh. Nada sai do computador."""
import base64, json, sys
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import parse_qs
reg = {"imagens": [], "sons": [], "textos": [], "get": 0}
modo = {"imagem": "ok", "texto": "ok"}
class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def responde(self, codigo, corpo=b"", local=None):
        self.send_response(codigo)
        if local: self.send_header("Location", local)
        self.send_header("Content-Length", str(len(corpo))); self.end_headers(); self.wfile.write(corpo)
    def do_GET(self):
        if self.path == "/registro": return self.responde(200, json.dumps(reg).encode())
        if self.path.startswith("/modo/"):
            _, _, k, v = self.path.split("/"); modo[k] = v; return self.responde(200)
        reg["get"] += 1
        self.responde(200, json.dumps({"id": "A" * 33, "pasta": modo["imagem"] == "pasta"} if modo["imagem"] in ("ok", "pasta") else {"erro": "limite"}).encode())
    def do_POST(self):
        corpo = self.rfile.read(int(self.headers["Content-Length"]))
        if self.path == "/imagem":
            d = json.loads(corpo)
            if "imagem" in d:
                b = base64.b64decode(d["imagem"], validate=True); reg["imagens"].append([len(b), b[:3].hex(), b[-2:].hex()])
            if "som" in d:
                b = base64.b64decode(d["som"], validate=True); reg["sons"].append([len(b), b[:4].hex()])
            destino = "https://example.invalid/x" if modo["imagem"] == "fora" else f"http://127.0.0.1:{self.server.server_port}/eco"
            return self.responde(302, b"", destino)
        reg["textos"].append({k: v[0] for k, v in parse_qs(corpo.decode()).items()})
        self.responde(200, "Chamado recebido".encode() if modo["texto"] == "ok" else b"erro")
s = HTTPServer(("127.0.0.1", 0), H)
open(sys.argv[1], "w").write(str(s.server_port))
s.serve_forever()
