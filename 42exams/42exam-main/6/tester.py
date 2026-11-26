#!/usr/bin/env python3
# Uso: python3 tester.py [mini_serv.c]   (desde la carpeta 6)
import os, re, signal, socket, struct, subprocess, sys, threading, time, random

D = os.path.dirname(os.path.abspath(__file__))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(D, "mini_serv.c")
BIN = "/tmp/mini_serv_tester_bin"
OK = []; KO = []; SK = []
C = not os.environ.get("NO_COLOR")
G, R, Y, B, X = ("\033[32m", "\033[31m", "\033[33m", "\033[1;36m", "\033[0m") if C else ("",) * 5

class Skip(Exception): pass

def read_n(c, n, t=5):
    buf, end = b"", time.time() + t
    while len(buf) < n and time.time() < end:
        c.settimeout(max(0.01, end - time.time()))
        try: d = c.recv(65536)
        except (socket.timeout, OSError): break
        if not d: break
        buf += d
    return buf

def got(c, exp, t=5):
    d = read_n(c, len(exp), t)
    assert d == exp, "esperaba %r y llego %r" % (exp[:80], d[:80])

def silent(c, t=0.4):
    c.settimeout(t)
    try: d = c.recv(65536)
    except socket.timeout: return
    assert False, "no debia llegar nada y llego %r" % (d[:80],)

def bg(c, n):
    r = {}
    th = threading.Thread(target=lambda: r.update(d=read_n(c, n, 20)))
    th.start()
    return th, r

class Srv:
    def __enter__(self):
        s = socket.socket(); s.bind(("127.0.0.1", 0)); self.port = s.getsockname()[1]; s.close()
        self.p = subprocess.Popen([BIN, str(self.port)], stderr=subprocess.PIPE)
        time.sleep(0.3)
        assert self.p.poll() is None, "el server murio al arrancar"
        self.cl = []
        return self
    def c(self):
        s = socket.create_connection(("127.0.0.1", self.port)); self.cl.append(s)
        time.sleep(0.05)
        return s
    def __exit__(self, *a):
        for s in self.cl: s.close()
        self.p.kill(); self.p.wait(); self.p.stderr.close()

def run_once(args):
    p = subprocess.run([BIN] + args, capture_output=True, timeout=5)
    return p.returncode, p.stderr

def test(f):
    try:
        f(); OK.append(f.__name__); print("  %s[OK]%s %s" % (G, X, f.__name__))
    except Skip as e:
        SK.append(f.__name__); print("  %s[--]%s %s (saltado: %s)" % (Y, X, f.__name__, e))
    except Exception as e:
        KO.append(f.__name__); print("  %s[KO] %s -> %s: %s%s" % (R, f.__name__, type(e).__name__, e, X))

# ---------------- compilacion y reglas ----------------
def compila():
    r = subprocess.run(["cc", "-Wall", "-Wextra", "-Werror", "-o", BIN, SRC], capture_output=True, text=True)
    assert r.returncode == 0, "no compila:\n" + r.stderr

def sin_define():
    assert not re.search(r"^\s*#\s*define", open(SRC).read(), re.M), "hay #define (prohibido)"

def funciones_permitidas():
    ok = set("write close select socket accept listen send recv bind strstr malloc realloc free calloc bzero atoi sprintf strlen exit strcpy strcat memset htons htonl".split())
    ign = ("_ITM", "__gmon", "__cxa", "__libc_start_main", "__stack_chk_fail", "__fdelt_chk")
    out = subprocess.run(["nm", "-u", BIN], capture_output=True, text=True).stdout
    mal = []
    for l in out.splitlines():
        n = l.split()[-1].split("@")[0]
        if n.startswith(ign): continue
        b = n[2:] if n.startswith("__") else n
        if b.endswith("_chk"): b = b[:-4]
        if b not in ok: mal.append(n)
    assert not mal, "funciones no permitidas: %s" % mal

# ---------------- argumentos y errores ----------------
def args_0():
    c, e = run_once([]); assert (c, e) == (1, b"Wrong number of arguments\n"), (c, e)

def args_2():
    c, e = run_once(["1234", "5678"]); assert (c, e) == (1, b"Wrong number of arguments\n"), (c, e)

def bind_falla():
    s = socket.socket(); s.bind(("127.0.0.1", 0)); s.listen(1)
    c, e = run_once([str(s.getsockname()[1])]); s.close()
    assert (c, e) == (1, b"Fatal error\n"), (c, e)

def solo_127():
    if not os.path.exists("/proc/net/tcp"): raise Skip("solo Linux")
    with Srv() as s:
        t = open("/proc/net/tcp").read().upper()
        assert "0100007F:%04X 00000000:0000 0A" % s.port in t, "no escucha solo en 127.0.0.1"

# ---------------- protocolo ----------------
def ids_y_llegada():
    with Srv() as s:
        a = s.c(); silent(a)
        b = s.c(); got(a, b"server: client 1 just arrived\n"); silent(b)
        c = s.c(); got(a, b"server: client 2 just arrived\n"); got(b, b"server: client 2 just arrived\n"); silent(c)

def mensaje_simple():
    with Srv() as s:
        a, b, c = s.c(), s.c(), s.c()
        got(a, b"server: client 1 just arrived\nserver: client 2 just arrived\n"); got(b, b"server: client 2 just arrived\n")
        a.send(b"hola\n")
        got(b, b"client 0: hola\n"); got(c, b"client 0: hola\n"); silent(a)
        c.send(b"que tal\n")
        got(a, b"client 2: que tal\n"); got(b, b"client 2: que tal\n"); silent(c)

def multilinea():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        a.send(b"uno\ndos\ntres\n")
        got(b, b"client 0: uno\nclient 0: dos\nclient 0: tres\n"); silent(b)

def linea_vacia():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        a.send(b"\n\nx\n"); got(b, b"client 0: \nclient 0: \nclient 0: x\n")

def mensaje_partido():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        a.send(b"hel"); time.sleep(0.2); silent(b, 0.2)
        a.send(b"lo\n"); got(b, b"client 0: hello\n")
        a.send(b"a\nb"); got(b, b"client 0: a\n"); silent(b, 0.2)
        a.send(b"c\nd"); got(b, b"client 0: bc\n"); silent(b, 0.2)

def sin_salto_no_se_reenvia():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        a.send(b"sin salto"); silent(b, 0.5)

def buffers_independientes():
    with Srv() as s:
        a, b, c = s.c(), s.c(), s.c(); got(a, b"server: client 1 just arrived\nserver: client 2 just arrived\n"); got(b, b"server: client 2 just arrived\n")
        a.send(b"AA"); b.send(b"BB"); time.sleep(0.2)
        a.send(b"1\n"); b.send(b"2\n")
        d = read_n(c, len(b"client 0: AA1\nclient 1: BB2\n"))
        assert sorted(d.splitlines(True)) == [b"client 0: AA1\n", b"client 1: BB2\n"], d

def salida():
    with Srv() as s:
        a, b, c = s.c(), s.c(), s.c(); got(a, b"server: client 1 just arrived\nserver: client 2 just arrived\n"); got(b, b"server: client 2 just arrived\n")
        b.send(b"incompleto"); time.sleep(0.1); b.close()
        got(a, b"server: client 1 just left\n"); got(c, b"server: client 1 just left\n")
        d = s.c(); got(a, b"server: client 3 just arrived\n"); got(c, b"server: client 3 just arrived\n"); silent(d)
        d.send(b"ok\n"); got(a, b"client 3: ok\n")

def salida_abrupta_rst():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        b.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0)); b.close()
        got(a, b"server: client 1 just left\n")
        c = s.c(); got(a, b"server: client 2 just arrived\n"); a.send(b"vivo\n"); got(c, b"client 0: vivo\n")

def cierre_simultaneo():
    if not hasattr(signal, "SIGSTOP"): raise Skip("solo Linux/Mac")
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        os.kill(s.p.pid, signal.SIGSTOP)  # b se cierra y a escribe antes de que el server mire
        b.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii", 1, 0)); b.close()
        a.send(b"hola\n"); time.sleep(0.2)
        os.kill(s.p.pid, signal.SIGCONT); time.sleep(0.3)
        assert s.p.poll() is None, "el server murio (codigo %s; -13 = SIGPIPE, usa MSG_NOSIGNAL en send)" % s.p.returncode
        got(a, b"server: client 1 just left\n")
        c = s.c(); got(a, b"server: client 2 just arrived\n"); a.send(b"vivo\n"); got(c, b"client 0: vivo\n")

def mensaje_enorme():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        m = b"client 0: " + b"x" * 300000 + b"\n"
        th, r = bg(b, len(m)); a.sendall(m[10:]); th.join()
        assert r["d"] == m, "mensaje grande corrupto (%d de %d bytes)" % (len(r["d"]), len(m))

def muchas_lineas_de_golpe():
    with Srv() as s:
        a, b = s.c(), s.c(); got(a, b"server: client 1 just arrived\n")
        ls = [b"linea %d\n" % i for i in range(4000)]
        exp = b"".join(b"client 0: " + l for l in ls)
        th, r = bg(b, len(exp)); a.sendall(b"".join(ls)); th.join()
        assert r["d"] == exp, "faltan o llegan mal las lineas (%d de %d bytes)" % (len(r["d"]), len(exp))

def cliente_lento_no_se_desconecta():
    with Srv() as s:
        a, b, c = s.c(), s.c(), s.c(); got(a, b"server: client 1 just arrived\nserver: client 2 just arrived\n"); got(b, b"server: client 2 just arrived\n")
        l = b"y" * 999 + b"\n"; n = 200
        th, r = bg(b, n * (len(l) + 10))
        for _ in range(n): a.sendall(l)
        th.join(); assert len(r["d"]) == n * (len(l) + 10), "el cliente rapido no recibio todo"
        got(c, (b"client 0: " + l) * n, 10)
        a.send(b"sigo\n"); got(c, b"client 0: sigo\n"); got(b, b"client 0: sigo\n")

def muchos_clientes():
    with Srv() as s:
        N = 40; cs = [s.c() for _ in range(N)]
        for k, c in enumerate(cs):
            got(c, b"".join(b"server: client %d just arrived\n" % j for j in range(k + 1, N)))
        cs[0].send(b"hi\n")
        for c in cs[1:]: got(c, b"client 0: hi\n")
        cs[N - 1].close(); got(cs[0], b"server: client %d just left\n" % (N - 1))

def sin_fugas_de_fd():
    if not os.path.isdir("/proc/self/fd"): raise Skip("solo Linux")
    with Srv() as s:
        fd = "/proc/%d/fd" % s.p.pid; base = len(os.listdir(fd))
        for _ in range(30):
            c = s.c(); c.send(b"x\nparcial"); c.close()
        time.sleep(0.5)
        assert len(os.listdir(fd)) == base, "fugas de fd: %d -> %d" % (base, len(os.listdir(fd)))

def sin_fugas_de_memoria():
    if subprocess.run(["which", "valgrind"], capture_output=True).returncode: raise Skip("no hay valgrind")
    s = socket.socket(); s.bind(("127.0.0.1", 0)); port = s.getsockname()[1]; s.close()
    p = subprocess.Popen(["valgrind", "--leak-check=full", BIN, str(port)], stderr=subprocess.PIPE, text=True)
    end = time.time() + 30
    while True:  # valgrind tarda en arrancar: esperar a que el puerto responda
        try: socket.create_connection(("127.0.0.1", port)).close(); break
        except OSError:
            assert time.time() < end and p.poll() is None, "valgrind no arranco el server"
            time.sleep(0.2)
    for _ in range(10):
        assert p.poll() is None, "el server murio (codigo %s; -13 = SIGPIPE, usa MSG_NOSIGNAL en send)" % p.returncode
        c = socket.create_connection(("127.0.0.1", port)); c.send(b"a\nb\nparcial"); time.sleep(0.05); c.close()
    time.sleep(1); p.send_signal(2); err = p.communicate(timeout=30)[1]
    assert "ERROR SUMMARY" in err, "valgrind no dio informe:\n" + err[-500:]
    for k in ("definitely lost", "indirectly lost"):
        m = re.search(k + r": ([\d,]+) bytes", err)
        assert not m or m.group(1) == "0", "valgrind: %s %s bytes" % (k, m.group(1))

if __name__ == "__main__":
    print("%s== compilacion y reglas ==%s" % (B, X))
    test(compila)
    if "compila" in KO: sys.exit(1)
    for f in (sin_define, funciones_permitidas): test(f)
    print("%s== argumentos y errores ==%s" % (B, X))
    for f in (args_0, args_2, bind_falla, solo_127): test(f)
    print("%s== protocolo ==%s" % (B, X))
    for f in (ids_y_llegada, mensaje_simple, multilinea, linea_vacia, mensaje_partido, sin_salto_no_se_reenvia,
              buffers_independientes, salida, salida_abrupta_rst, cierre_simultaneo): test(f)
    print("%s== carga y estres ==%s" % (B, X))
    for f in (mensaje_enorme, muchas_lineas_de_golpe, cliente_lento_no_se_desconecta, muchos_clientes): test(f)
    print("%s== fugas ==%s" % (B, X))
    for f in (sin_fugas_de_fd, sin_fugas_de_memoria): test(f)
    print("\n%s%d OK%s, %s%d KO%s, %s%d saltados%s -> %s" % (G, len(OK), X, R, len(KO), X, Y, len(SK), X,
          (G + "APRUEBAS" if not KO else R + "SUSPENDES") + X))
    sys.exit(1 if KO else 0)
