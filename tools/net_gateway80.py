# Passerelle HTTP transparente pour l'ST émulé : liée à 0.0.0.0:80 (exemption
# macOS INADDR_ANY). localdns.py répond 10.0.2.2 (= loopback hôte via le NAT)
# pour tout nom ; la PREMIÈRE requête donne le vrai serveur (en-tête Host), puis
# la connexion est pompée dans les deux sens (keep-alive HTTP/1.1 intact) —
# HTTP authentique de bout en bout côté ST, sortie hôte par un process autorisé.
#
# L'écoute sur toutes les interfaces est imposée par macOS (port < 1024 sans root) ;
# le service, lui, n'est rendu qu'à la boucle locale, d'où arrive le NAT : sinon tout
# poste du réseau disposait d'un relais HTTP ouvert. Contrôle : tools/check_net_helpers.py.
import ipaddress, socket, sys, threading, re

MAX_HEAD = 64 * 1024            # en-tête de requête : au-delà, la connexion est fermée
MAX_CLIENTS = 64                # connexions servies à la fois


def local_peer(address):
    """Vrai si l'appelant est sur la boucle locale (le NAT de NeoST en sort)."""
    try:
        return ipaddress.ip_address(address).is_loopback
    except ValueError:
        return False


def read_head(c):
    """En-tête de la première requête, ou None (connexion fermée, en-tête sans fin)."""
    head = b''
    while b'\r\n\r\n' not in head:
        if len(head) > MAX_HEAD:
            return None
        d = c.recv(4096)
        if not d:
            return None
        head += d
    return head


def upstream_host(head):
    """Nom du serveur demandé (en-tête Host), ou None s'il manque."""
    m = re.search(rb'\r\nHost:[ \t]*([^\r\n:]+)', head, re.IGNORECASE)
    host = m.group(1).decode('latin-1').strip() if m else ''
    return host or None


def upstream_address(host, resolve=socket.getaddrinfo):
    """Adresse IPv4 du serveur, ou None s'il désigne cette machine.

    « Host: localhost » ramenait la passerelle sur elle-même : chaque connexion en
    ouvrait une autre, jusqu'à épuiser les descripteurs. L'adresse vérifiée est celle
    qui sert à la connexion (pas de seconde résolution)."""
    for info in resolve(host, 80, socket.AF_INET, socket.SOCK_STREAM):
        address = info[4][0]
        ip = ipaddress.ip_address(address)
        if ip.is_loopback or ip.is_unspecified or ip.is_multicast:
            return None
        return address
    return None


def pump(src, dst):
    try:
        while True:
            d = src.recv(16384)
            if not d:
                break
            dst.sendall(d)
    except OSError:
        pass
    try:
        dst.shutdown(socket.SHUT_WR)
    except OSError:
        pass


def handle(c, slots):
    try:
        c.settimeout(120)
        head = read_head(c)
        host = upstream_host(head) if head else None
        if not host:
            return
        address = upstream_address(host)
        if not address:
            print('gw: refused', host, flush=True)
            return
        print('gw:', host, head.split(b'\r\n', 1)[0].decode('latin-1'), flush=True)
        up = socket.create_connection((address, 80), timeout=25)
        up.settimeout(120)
        up.sendall(head)
        t = threading.Thread(target=pump, args=(c, up), daemon=True)
        t.start()
        pump(up, c)
        t.join(timeout=130)
        up.close()
    except Exception as e:
        print('gw err:', e, flush=True)
    finally:
        c.close()
        slots.release()


def serve(s):
    slots = threading.BoundedSemaphore(MAX_CLIENTS)
    while True:
        conn, peer = s.accept()
        if not local_peer(peer[0]) or not slots.acquire(blocking=False):
            conn.close()
            continue
        threading.Thread(target=handle, args=(conn, slots), daemon=True).start()


def main(argv):
    port = int(argv[1]) if len(argv) > 1 else 80
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(('0.0.0.0', port)); s.listen(16)
    print(f'gw: listening 0.0.0.0:{port} (loopback clients only)', flush=True)
    serve(s)


if __name__ == '__main__':
    main(sys.argv)
