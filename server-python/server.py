import socket
import threading

clients = {}
channels = {}

def handle_NAME(conn, line, old_pseudo=None):
    line = line.strip()
    if not line.startswith("NAME"):
        conn.send(f"ERR! 02\n".encode())
        return None
    parts = line.split()
    if len(parts) != 2:
        conn.send(f"ERR! 10\n".encode())
        return None
    pseudo = parts[1].strip()
    if len(pseudo) > 15:
        conn.send(f"ERR! 10\n".encode())
        return None
    if not pseudo.isascii() or not pseudo.isprintable():
        conn.send(f"ERR! 10\n".encode())
        return
    if pseudo in clients:
        conn.send(f"ERR! 12\n".encode())
        return None
    if old_pseudo in clients:
        del clients[old_pseudo]
        for channel_name in channels:
            members = channels[channel_name]
            for i, (c, p) in enumerate(members):
                if c == conn and p == old_pseudo:
                    members[i] = (conn, pseudo)
    clients[pseudo] = conn
    conn.send(f"OKAY\n".encode())
    return pseudo

def handle_PING(conn, line):
    line = line.strip()
    if line == "PING":
        conn.send(f"PONG\n".encode())
def handle_JOIN(conn, pseudo, channel_name):
    if pseudo not in clients:
        conn.send(f"ERR! 11\n".encode())
        return
    if len(channel_name.encode()) < 1 or len(channel_name.encode()) > 15:
        conn.send(f"ERR! 10\n".encode())
        return
    if not channel_name.isascii() or not channel_name.isprintable():
        conn.send(f"ERR! 10\n".encode())
        return
    if ' ' in channel_name:
        conn.send(f"ERR! 10\n".encode())
        return
    if channel_name not in channels:
        channels[channel_name] = []
    members = channels[channel_name]
    if (conn, pseudo) in members:
        conn.send(f"MEMB {channel_name} {len(members)}\n".encode())
        for c, p in members:
            conn.send(f"{p}\n".encode())
        return
    members.append((conn, pseudo))
    conn.send(f"MEMB {channel_name} {len(members)}\n".encode())
    for c, p in members:
        conn.send(f"{p}\n".encode())
    for c, p in members:
        if (c, p) != (conn, pseudo):
            c.send(f"JOIN {pseudo} {channel_name}\n".encode())

def handle_EXIT(conn, pseudo, channel_name):
    if channel_name not in channels:
        conn.send(f"ERR! 11\n".encode())
        return
    members = channels[channel_name]
    if pseudo not in clients:
        conn.send(f"ERR! 02\n".encode())
        return
    if (conn, pseudo) not in members:
        conn.send(f"ERR! 02\n".encode())
        return
    members.remove((conn, pseudo))
    conn.send(f"EXIT {channel_name}\n".encode())
    for c, p in members:
        c.send(f"EXIT {pseudo} {channel_name}\n".encode())
    if not members:
        del channels[channel_name]

def handle_TALK(conn, pseudo, channel_name, message):
    if len(message.encode()) < 1 or len(message.encode()) > 1024:
        conn.send(f"ERR! 20\n".encode())
        return
    if channel_name not in channels:
        conn.send(f"ERR! 11\n".encode())
        return
    members = channels[channel_name]
    if (conn, pseudo) not in members:
        conn.send(f"ERR! 11\n".encode())
        return
    for c, p in members:
        try:
            c.send(f"TALK {channel_name} {pseudo} {message}\n".encode())
        except:
            conn.send(f"ERR! 21\n".encode())
            return

def handle_QUIT(conn, pseudo):
    if pseudo in clients:
        del clients[pseudo]
    for channel_name in list(channels):
        members = channels[channel_name]
        if (conn, pseudo) in members:
            members.remove((conn, pseudo))
            for c, p in members:
                c.send(f"EXIT {pseudo} {channel_name}\n".encode())
        if not members:
            del channels[channel_name]
    conn.close()

def handle_PRIV(conn, pseudo, target_pseudo, message):
    if target_pseudo not in clients:
        conn.send(f"ERR! 11\n".encode())
        return
    if len(message.encode()) < 1 or len(message.encode()) > 1024:
        conn.send(f"ERR! 20\n".encode())
        return
    target_conn = clients[target_pseudo]
    try:
        target_conn.send(f"PRIV {pseudo} {message}\n".encode())
        conn.send(f"SENT {target_pseudo}\n".encode())
    except:
        conn.send(f"ERR! 21\n".encode())

def handle_LIST(conn):
    conn.send(f"LIST {len(channels)}\n".encode())
    for channel_name in channels:
        conn.send(f"{channel_name}\n".encode())

def handle_client(conn, addr):
    print(f"Connection from {addr}")
    pseudo = None

    #conn.settimeout(15)

    try:
        while not pseudo:
            data = conn.recv(4096)
            if not data:
                conn.close()
                return
            line = data.decode().strip()
            if not line:
                conn.send("ERR! 01\n".encode())
                continue
            pseudo = handle_NAME(conn, line)
        while True:
            data = conn.recv(4096)
            if not data:
                print(f"{pseudo} at {addr} disconnected")
                if pseudo in clients:
                    del clients[pseudo]
                for channel_name in list(channels):
                    members = channels[channel_name]
                    if (conn, pseudo) in members:
                        members.remove((conn, pseudo))
                        for c, p in members:
                            try:
                                c.send(f"EXIT {pseudo} {channel_name}\n".encode())
                            except:
                                pass
                    if not members:
                        del channels[channel_name]
                conn.close()
                return
            line = data.decode().strip()
            print(f"{pseudo} sent: {line}")

            parts = line.split()
            if len(parts) == 0:
                conn.send(f"ERR! 01\n".encode())
                continue
            if parts[0] == "NAME":
                new_pseudo = handle_NAME(conn, line, pseudo)
                if new_pseudo:
                    pseudo = new_pseudo
            elif parts[0] == "PING":
                handle_PING(conn, line)
            elif parts[0] == "JOIN":
                if len(parts) != 2:
                    conn.send(f"ERR! 01\n".encode())
                else:
                    handle_JOIN(conn, pseudo, parts[1])
            elif parts[0] == "EXIT":
                if len(parts) != 2:
                    conn.send(f"ERR! 01\n".encode())
                else:
                    handle_EXIT(conn, pseudo, parts[1])
            elif parts[0] == "TALK":
                talk_parts = line.split(maxsplit=2)
                if len(talk_parts) != 3:
                    conn.send(f"ERR! 01\n".encode())
                else:
                    handle_TALK(conn, pseudo, talk_parts[1], talk_parts[2])
            elif parts[0] == "QUIT":
                handle_QUIT(conn, pseudo)
                return
            elif parts[0] == "PRIV":
                priv_parts = line.split()
                if len(priv_parts) != 3:
                    conn.send(f"ERR! 01\n".encode())
                else:
                    handle_PRIV(conn, pseudo, priv_parts[1], priv_parts[2])
            elif parts[0] == "LIST":
                handle_LIST(conn)
            else:
                conn.send(f"ERR! 01\n".encode())

    except ConnectionResetError:
        if pseudo in clients:
            del clients[pseudo]
            print(f"{pseudo} at {addr} disconnected abruptly")
        for channel_name in list(channels):
            members = channels[channel_name]
            if (conn, pseudo) in members:
                members.remove((conn, pseudo))
                for c, p in members:
                    try:
                        c.send(f"EXIT {pseudo} {channel_name}\n".encode())
                    except:
                        pass
            if not members:
                del channels[channel_name]
        conn.close()

    # except socket.timeout:
    #     print(f"{pseudo} at {addr} timed out")
    #     if pseudo in clients:
    #         del clients[pseudo]
    #     for channel_name in list(channels):
    #         members = channels[channel_name]
    #         if (conn, pseudo) in members:
    #             members.remove((conn, pseudo))
    #             for c, p in members:
    #                 try:
    #                     c.send(f"EXIT {pseudo} {channel_name}\n".encode())
    #                 except:
    #                     pass
    #         if not members:
    #             del channels[channel_name]
    #     conn.close()


def main():
    host = "127.0.0.1"
    port = 1234

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind((host, port))
        s.listen()
        print(f"Server listening on {host}:{port}")
        while True:
            conn, addr = s.accept()
            thread = threading.Thread(target=handle_client, args=(conn, addr))
            thread.start()

if __name__ == "__main__":
    try:
        main()

    except KeyboardInterrupt:
        for pseudo in clients:
            try:
                clients[pseudo].close()
            except:
                pass
        print("Server stopped.")