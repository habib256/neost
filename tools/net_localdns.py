# Résolveur DNS local pour l'ST émulé : lié à 0.0.0.0:53 (exemption macOS
# INADDR_ANY, pas de root), il résout par l'hôte (process autorisé du pare-feu)
# et répond des A records au ST via le NAT SLIRP (NAMESERVER = 10.0.2.2).
#
# L'écoute sur toutes les interfaces est imposée par macOS (port < 1024 sans root) ;
# le service, lui, n'est rendu qu'à la boucle locale, d'où arrive le NAT. Contrôle :
# tools/check_net_helpers.py.
import ipaddress, socket, sys

GATEWAY = '10.0.2.2'            # passerelle loopback (net_gateway80.py)


def local_peer(address):
    """Vrai si l'appelant est sur la boucle locale (le NAT de NeoST en sort)."""
    try:
        return ipaddress.ip_address(address).is_loopback
    except ValueError:
        return False


def qname(data):
    # Décode le nom de la question (offset 12), rend (nom, offset après).
    # Un pointeur de compression ou un nom sans fin n'a rien à faire dans une question.
    parts, i = [], 12
    while True:
        if i >= len(data):
            raise ValueError('question tronquée')
        n = data[i]
        if n == 0:
            break
        if n > 63 or i + 1 + n > len(data):
            raise ValueError('étiquette invalide')
        parts.append(data[i+1:i+1+n].decode('latin-1')); i += 1 + n
    if not parts or i + 5 > len(data):
        raise ValueError('question tronquée')
    return '.'.join(parts), i + 1


def reply(data, resolve=socket.gethostbyname):
    """Réponse à une requête DNS, ou None s'il ne faut pas répondre.

    Une RÉPONSE (bit QR) n'en reçoit jamais : répondre à tout faisait qu'un seul paquet
    à l'adresse source usurpée (ce résolveur lui-même, ou un autre serveur DNS) lançait
    un échange sans fin entre les deux."""
    if len(data) < 17 or data[2] & 0x80 or data[4:6] != b'\x00\x01':
        return None
    name, qend = qname(data)
    try:
        resolve(name)                               # le nom existe-t-il vraiment ?
        ipb = bytes(int(x) for x in GATEWAY.split('.'))
        flags, an = b'\x81\x80', b'\x00\x01'
        answer = (b'\xc0\x0c\x00\x01\x00\x01\x00\x00\x00\x3c\x00\x04' + ipb)
        print('dns:', name, '->', GATEWAY, flush=True)
    except (OSError, UnicodeError):
        flags, an, answer = b'\x81\x83', b'\x00\x00', b''   # NXDOMAIN
        print('dns:', name, '-> NXDOMAIN', flush=True)
    return (data[:2] + flags + data[4:6] + an + b'\x00\x00\x00\x00'
            + data[12:qend + 4] + answer)


def serve(s):
    while True:
        data, peer = s.recvfrom(512)
        if not local_peer(peer[0]):
            continue
        try:
            resp = reply(data)
            if resp is not None:
                s.sendto(resp, peer)
        except Exception as e:
            print('dns err:', e, flush=True)


def main(argv):
    port = int(argv[1]) if len(argv) > 1 else 53
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind(('0.0.0.0', port))
    print(f'dns: listening 0.0.0.0:{port} (loopback clients only)', flush=True)
    serve(s)


if __name__ == '__main__':
    main(sys.argv)
