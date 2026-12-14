"""Linux host test. Compile projection.cpp with -DPROJECTION_CAPTURE before running."""
import contextlib
import json
import pathlib
import socket
import struct
import subprocess
import sys
import tempfile

import projection_bridge as bridge


VIDEO = b"\0\0\0\1\x67\x42\x80\0\0\0\1\x65\x13\x77"
PCM = bytes(range(256)) * 8


@contextlib.contextmanager
def receiver(*args):
    exe = pathlib.Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as folder:
        child = subprocess.Popen([str(exe), *args], cwd=folder, stderr=subprocess.PIPE)
        try:
            yield child, pathlib.Path(folder)
        finally:
            if child.poll() is None:
                child.kill()
            child.wait()
            child.stderr.close()


def check_result(child, folder, failure=None):
    rc = child.wait(timeout=5)
    logs = child.stderr.read()
    if failure:
        assert rc == 1 and failure in logs, (rc, logs)
    else:
        assert rc == 0, (rc, logs)
        assert (folder / "received.h264").read_bytes() == VIDEO
        assert (folder / "received.pcm").read_bytes() == PCM


def test_adapter(phone=3, failure=None, low=False):
    with receiver("--relay", *(["--720p"] if low else [])) as (child, folder):
        assert b"Waiting" in child.stderr.readline()
        with socket.create_connection(("127.0.0.1", 5288), 3) as conn:
            messages = [bridge.read_command(conn) for _ in range(7)]
            assert [bridge.parse_header(p[:16])[1] for p in messages] == [153, 1, 25, 8, 8, 8, 8]
            size = (1280, 720) if low else (1920, 1080)
            assert struct.unpack("<7I", messages[1][16:])[:3] == (*size, 30)
            settings = json.loads(messages[2][16:])
            assert (settings["androidAutoSizeW"], settings["androidAutoSizeH"]) == size
            tx, rx = socket.socketpair()
            with tx, rx:
                tx.sendall(b"".join(messages[:2]) * 2)
                assert bridge.replay_size(rx) == size
                assert bridge.replay_size(rx, "1080p") == (1920, 1080)
            if failure:
                conn.sendall(bridge.packet(6, VIDEO)[:-1])
            else:
                conn.sendall(bridge.packet(2, struct.pack("<I", phone)))
                if phone == 3:
                    assert bridge.read_command(conn) == bridge.packet(8, struct.pack("<I", 12))
                for chunk in (VIDEO[:9], VIDEO[9:]):
                    conn.sendall(bridge.packet(6, bytes(20) + chunk))
                conn.sendall(bridge.packet(7, struct.pack("<IfI", 4, 1.0, 1) + PCM))
                conn.sendall(bridge.packet(4))
            conn.shutdown(socket.SHUT_WR)
            check_result(child, folder, failure)


def command(kind, payload=b""):
    return struct.pack(">HHI", len(payload), 0, kind) + payload


def stream(kind, payload):
    return struct.pack(">III", len(payload), 0, kind) + payload


def read_control(sock):
    length, _, kind = struct.unpack(">HHI", bridge.read_exact(sock, 8))
    return kind, bridge.read_exact(sock, length)


def test_carlife(failure=None, low=False):
    with contextlib.ExitStack() as stack:
        servers = []
        for port in (7240, 8240, 9240, 9241, 9242, 9340):
            listener = stack.enter_context(socket.socket())
            listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            listener.bind(("127.0.0.1", port))
            listener.listen(1)
            listener.settimeout(4)
            servers.append(listener)
        with receiver("--carlife", "127.0.0.1", *(["--720p"] if low else [])) as (child, folder):
            sockets = [stack.enter_context(s.accept()[0]) for s in servers]
            for sock in sockets:
                sock.settimeout(4)
            cmd, video, media, tts, _, _ = sockets
            assert read_control(cmd) == (0x18001, b"\x08\x01\x10\x00")
            if failure:
                cmd.sendall(command(0x10002, b"\x08\x00"))
            else:
                cmd.sendall(command(0x10002, b"\x08\x01"))
                assert read_control(cmd)[0] == 0x18003
                params = bytes.fromhex("08 80 0a 10 d0 05 18 1e" if low else "08 80 0f 10 b8 08 18 1e")
                assert read_control(cmd) == (0x18007, params)
                cmd.sendall(command(0x10008, params))
                assert read_control(cmd) == (0x18009, b"")
                audio_params = bytes.fromhex("08 80 f7 02 10 02 18 10")
                video.sendall(stream(0x20001, VIDEO[:9]) + stream(0x20001, VIDEO[9:]))
                # Queue video first. The receiver polls video before media on each pass.
                media.sendall(stream(0x30001, audio_params) + stream(0x30006, PCM))
                media.shutdown(socket.SHUT_WR)
            check_result(child, folder, failure)


if __name__ == "__main__":
    test_adapter(3)
    test_adapter(5)
    test_adapter(5, low=True)
    test_adapter(failure=b"Incomplete adapter record")
    test_carlife()
    test_carlife(low=True)
    test_carlife(failure=b"version rejected")
    print("PASS: 1080p30/720p30, adapter types 3/5, Android Auto size, split Annex B, PCM, truncation, CarLife v1")
