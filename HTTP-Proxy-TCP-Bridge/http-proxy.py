import select
import socket
import threading
from scapy.all import *

def threaded(fn):
    def wrapper(*args, **kwargs):
        _thread = threading.Thread(target=fn, args=args, kwargs=kwargs)
        _thread.start()
        return _thread

    return wrapper

class HTTPProxy(object):

    def __init__(self, host, port, dst_host, dst_port):
        self.host = host
        self.port = port
        self.dst_host = dst_host
        self.dst_port = dst_port

        self.server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.server.settimeout(1)
        self.server.bind((self.host, self.port))
        self.stop = False

    @threaded
    def tunnel(self, client_sock: socket.socket, chunk_size=1024):
        try:
            server_sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            server_sock.connect((self.dst_host, self.dst_port))

            while not self.stop:
                r, w, x = select.select([client_sock, server_sock], [], [], 1)
                if client_sock in r:
                    data = client_sock.recv(chunk_size)
                    if len(data) == 0:
                        break
                    if self.is_http(data):
                        self.send_packet(data)
                    server_sock.sendall(data)

                if server_sock in r:
                    data = server_sock.recv(chunk_size)
                    if len(data) == 0:
                        break
                    client_sock.sendall(data)
        except Exception as exp:
            print("Tunnel exception:", exp)
        finally:
            try:
                server_sock.close()
            except:
                pass
            try:
                client_sock.close()
            except:
                pass

    def send_packet(self, data):
        ip_layer = IP(dst=self.dst_host)
        tcp_layer = TCP(dport=self.dst_port)
        packet = ip_layer / tcp_layer / Raw(load=data)
        send(packet)

    def is_http(self, data):
        try:
            data_str = data.decode('utf-8')
            if data_str.startswith(('GET', 'POST', 'PUT', 'DELETE', 'HEAD', 'OPTIONS', 'PATCH')):
                return True
        except UnicodeDecodeError:
            return False
        return False

    def run(self) -> None:
        self.server.listen()

        while not self.stop:
            try:
                (sock, addr) = self.server.accept()
                if sock is None:
                    continue
                self.tunnel(sock)
            except KeyboardInterrupt:
                self.stop = True
            except TimeoutError:
                pass
            except Exception as exp:
                print("Exception:", exp)


if __name__ == "__main__":
    http_proxy = HTTPProxy("0.0.0.0", 8082, "192.168.1.105", 8000) # TODO: Change destination IP and port
    http_proxy.run()
