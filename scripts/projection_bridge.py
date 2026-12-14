"""Relay an AutoKit-compatible USB accessory to a board over adb forward."""
import argparse
import contextlib
import ipaddress
import os
import select
import socket
import struct
import subprocess
import threading
import time

MAGIC = 0x55AA55AA
HEADER = struct.Struct("<IIII")
MAX_PAYLOAD = 2 * 1024 * 1024
SIZES = {"1080p": (1920, 1080), "720p": (1280, 720)}


def parse_header(header):
    if len(header) != HEADER.size:
        raise ValueError("Short message header")
    magic, length, kind, inverse = HEADER.unpack(header)
    if magic != MAGIC or inverse != kind ^ 0xFFFFFFFF or length > MAX_PAYLOAD:
        raise ValueError("Invalid message header")
    return length, kind


def packet(kind, payload=b""):
    return HEADER.pack(MAGIC, len(payload), kind, kind ^ 0xFFFFFFFF) + payload


def read_exact(conn, count):
    data = bytearray()
    while len(data) < count:
        block = conn.recv(count - len(data))
        if not block:
            raise ConnectionError("Receiver closed the connection")
        data.extend(block)
    return bytes(data)


def read_command(conn):
    header = read_exact(conn, HEADER.size)
    length, _ = parse_header(header)
    return header + read_exact(conn, length)


@contextlib.contextmanager
def adapter():
    import usb.core
    import usb.util
    try:
        import libusb_package
        backend = libusb_package.get_libusb1_backend()
    except ImportError:
        backend = None
    devices = usb.core.find(find_all=True, idVendor=0x1314, backend=backend)
    matches = [dev for dev in devices if dev.idProduct in (0x1520, 0x1521)]
    if len(matches) != 1:
        raise RuntimeError(f"Expected one AutoKit USB adapter, found {len(matches)}")
    dev = matches[0]
    try:
        interface = dev.get_active_configuration()[(0, 0)]
        endpoints = {usb.util.endpoint_direction(ep.bEndpointAddress): ep for ep in interface
                     if usb.util.endpoint_type(ep.bmAttributes) == usb.util.ENDPOINT_TYPE_BULK}
        usb.util.claim_interface(dev, 0)
        yield endpoints[usb.util.ENDPOINT_IN], endpoints[usb.util.ENDPOINT_OUT]
    finally:
        usb.util.dispose_resources(dev)


def relay(conn, endpoints, keys=False):
    import usb.core
    if keys:
        import msvcrt
        print("WASD: navigate, Enter: select, Backspace: back, H: home, Space: play/pause")
        mapping = {"a": (100,), "d": (101,), "w": (113,), "s": (114,),
                   "\r": (104, 105), "\b": (106,), "h": (200,), " ": (203,)}
    src, dst = endpoints
    while True:
        if keys and msvcrt.kbhit():
            key = msvcrt.getwch().lower()
            if key in ("\0", "\xe0"):
                msvcrt.getwch()
            for code in mapping.get(key, ()):
                command = packet(8, struct.pack("<I", code))
                if dst.write(command, timeout=1000) != len(command):
                    raise IOError("Short USB key write")
        while select.select([conn], [], [], 0)[0]:
            command = read_command(conn)
            if dst.write(command, timeout=1000) != len(command):
                raise IOError("Short USB command write")
        try:
            header = bytes(src.read(HEADER.size, timeout=30))
        except usb.core.USBTimeoutError:
            continue
        length, _ = parse_header(header)
        data = bytearray(header)
        while length:
            part = src.read(length, timeout=1500)
            if not part:
                raise ConnectionError("USB adapter disconnected mid-message")
            data.extend(part)
            length -= len(part)
        conn.sendall(data)


def replay_size(conn, override=None):
    # The receiver sends a DPI file and then a 7-word Open message.
    dpi, opened = read_command(conn), read_command(conn)
    if parse_header(dpi[:16])[1] != 0x99 or parse_header(opened[:16]) != (28, 1):
        raise ValueError("Expected receiver DPI and Open messages")
    width, height, fps = struct.unpack_from("<III", opened, HEADER.size)
    if (width, height) not in SIZES.values() or fps != 30:
        raise ValueError(f"Unsupported receiver mode: {width}x{height} at {fps} fps")
    return SIZES[override] if override else (width, height)


def replay(conn, path, seconds, size=SIZES["1080p"]):
    width, height = size
    print(f"Replay: H.264 {width}x{height} at 30 fps, stereo 48 kHz", flush=True)
    vf = (f"fps=30,scale={width}:{height}:force_original_aspect_ratio=decrease,"
          f"pad={width}:{height}:(ow-iw)/2:(oh-ih)/2,setsar=1")
    cmd = ["ffmpeg", "-v", "error", "-i", path, "-t", str(seconds), "-an",
           "-vf", vf, "-c:v", "libx264", "-preset", "veryfast",
           "-tune", "zerolatency", "-pix_fmt", "yuv420p", "-x264-params",
           "aud=1:slices=1:threads=1:keyint=30", "-f", "h264", "-"]
    video = subprocess.check_output(cmd)
    audio = subprocess.check_output(["ffmpeg", "-v", "error", "-i", path, "-t",
                                     str(seconds), "-vn", "-ar", "48000", "-ac", "2",
                                     "-f", "s16le", "-"])
    marker = b"\x00\x00\x00\x01\x09"
    frames = video.split(marker)
    if frames[0] or len(frames) < 2:
        raise ValueError("Expected an Annex B stream with access unit delimiters")
    start = time.monotonic()
    for index, frame in enumerate(frames[1:]):
        while select.select([conn], [], [], 0)[0]:
            read_command(conn)
        time.sleep(max(0, start + index / 30 - time.monotonic()))
        frame = marker + frame
        for offset in range(0, len(frame), 48000):
            chunk = frame[offset:offset + 48000]
            meta = struct.pack("<5I", width, height, 0, len(chunk), 0)
            conn.sendall(packet(6, meta + chunk))
        pcm = audio[index * 6400:(index + 1) * 6400]
        if pcm:
            conn.sendall(packet(7, struct.pack("<IfI", 4, 1.0, 1) + pcm))
    conn.sendall(packet(4))
    print(f"Sent {len(frames) - 1} test frames, {min(len(audio), (len(frames)-1)*6400)} PCM bytes")


@contextlib.contextmanager
def deploy(adb, binary, phone, resolution):
    target = "/tmp/m238-projection"
    subprocess.run(adb + ["push", binary, target], check=True)
    mode = "--carlife " + str(phone) if phone else "--relay"
    if resolution == "720p":
        mode += " --720p"
    cmd = f"chmod 755 {target} && /usr/bin/m238-lvds-test normal && exec {target} {mode}"
    proc = subprocess.Popen(adb + ["shell", cmd], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace")
    ready = threading.Event()
    def display():
        for line in proc.stdout:
            print(line.rstrip(), flush=True)
            if "Waiting for ADB relay" in line:
                ready.set()
        ready.set()
    log = threading.Thread(target=display, daemon=True)
    log.start()
    try:
        if phone:
            while proc.poll() is None:
                time.sleep(0.25)
            if proc.returncode:
                raise RuntimeError("CarLife receiver exited with an error")
        elif not ready.wait(10) or proc.poll() is not None or not log.is_alive():
            raise RuntimeError("Receiver failed to start")
        yield
    finally:
        try:
            proc.wait(timeout=2)
        except subprocess.TimeoutExpired:
            proc.terminate()
            proc.wait(timeout=3)
        log.join(timeout=1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--serial", default="T113M238", help="ADB device serial")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--replay", metavar="MP4", help="Replay a local video with audio")
    mode.add_argument("--carlife", type=ipaddress.IPv4Address, help="Legacy CarLife phone IP seen from board")
    parser.add_argument("--deploy", metavar="ARM_BINARY", help="Install to /tmp and launch over ADB")
    parser.add_argument("--resolution", choices=SIZES,
                        help="Override replay or deployed receiver size (default: follow receiver)")
    parser.add_argument("--keys", action="store_true", help="Windows terminal controls for USB adapter")
    parser.add_argument("--seconds", type=int, choices=range(1, 31), default=8, metavar="1..30")
    args = parser.parse_args()
    if args.carlife and not args.deploy:
        parser.error("--carlife requires --deploy")
    if args.resolution and not (args.deploy or args.replay):
        parser.error("Set USB adapter size on the board before connecting or use --deploy")
    if args.keys and (args.replay or args.carlife or os.name != "nt"):
        parser.error("--keys requires a USB adapter and Windows")
    device = ["adb", "-s", args.serial]
    adb = device + ["forward"]
    with contextlib.ExitStack() as stack:
        endpoints = None if args.replay or args.carlife else stack.enter_context(adapter())
        if args.deploy:
            stack.enter_context(deploy(device, args.deploy, args.carlife, args.resolution))
        if args.carlife:
            return
        port = int(subprocess.check_output(adb + ["tcp:0", "tcp:5288"], text=True).strip())
        stack.callback(subprocess.run, adb + ["--remove", f"tcp:{port}"], check=False)
        conn = stack.enter_context(socket.create_connection(("127.0.0.1", port), timeout=5))
        if args.replay:
            replay(conn, args.replay, args.seconds, replay_size(conn, args.resolution))
        else:
            relay(conn, endpoints, args.keys)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
    except (OSError, ValueError, RuntimeError, ImportError, subprocess.CalledProcessError) as exc:
        raise SystemExit(str(exc)) from exc
