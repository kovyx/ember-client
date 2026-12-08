"""Plays Microsoft's, Xbox's and Mojang's part for EmberTest.exe.   fakeauth.py <port> <mode file>
Mode file: owned, notowned, unapproved, noxbox, declined or broken (read on every request)."""
import http.server, json, sys
polls = 0
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def send(self, code, obj):
        b = json.dumps(obj).encode(); self.send_response(code); self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b)
    def handle_any(self):
        global polls
        mode = open(sys.argv[2]).read().strip(); body = self.rfile.read(int(self.headers.get('Content-Length') or 0)).decode(); p = self.path
        print(mode, self.command, p.split('?')[0], body[:150], flush=True)
        if p.endswith('/devicecode'): polls = 0; return self.send(200, dict(user_code='EMBR2345', device_code='dev+code/1', verification_uri='https://www.microsoft.com/link', expires_in=900, interval=1))
        if p.endswith('/token'):
            polls += 1
            if 'device_code=dev%2Bcode%2F1' not in body: return self.send(400, dict(error='invalid_grant'))
            if polls < 4: return self.send(400, dict(error='authorization_pending'))
            return self.send(400, dict(error='authorization_declined')) if mode == 'declined' else self.send(200, dict(token_type='Bearer', access_token='MS' * 700))
        if p.endswith('/user/authenticate'): return self.send(200 if 'd=MSMS' in body else 400, dict(Token='USER' * 300))
        if p.endswith('/xsts/authorize'):
            if mode == 'noxbox': return self.send(401, dict(XErr=2148916233, Message=''))
            return self.send(200, dict(Token='XSTS' * 300, DisplayClaims=dict(xui=[dict(gtg='EmberTester', uhs='12345')])))
        if p.endswith('/login_with_xbox'):
            if mode == 'unapproved': return self.send(403, dict(errorMessage='Invalid app registration'))
            return self.send(200 if 'XBL3.0 x=12345;XSTS' in body else 401, dict(access_token='MC' * 400))
        if '/entitlements/license' in p:
            if mode == 'broken': return self.send(500, {})
            if self.headers.get('Authorization') != 'Bearer ' + 'MC' * 400: return self.send(401, {})
            names = ['product_minecraft', 'game_minecraft'] + (['product_minecraft_bedrock', 'game_minecraft_bedrock'] if mode == 'owned' else [])
            return self.send(200, dict(items=[dict(name=n, source='PURCHASE') for n in names]))
        self.send(404, {})
    do_GET = do_POST = handle_any
http.server.ThreadingHTTPServer(('127.0.0.1', int(sys.argv[1])), H).serve_forever()
