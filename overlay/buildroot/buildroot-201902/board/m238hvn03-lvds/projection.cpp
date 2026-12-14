// Linux host for Carlinkit AutoKit-compatible projection adapters.
// Wire format reference: node-CarPlay (see docs/projection.md).
#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <fstream>
#include <glob.h>
#include <linux/input.h>
#include <linux/usbdevice_fs.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdexcept>
#include <string>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#include "projection-output.h"

using Bytes = std::vector<unsigned char>;
using Clock = std::chrono::steady_clock;
using namespace std::chrono;
static volatile sig_atomic_t stopping;
static const uint32_t magic = 0x55aa55aa;
static const uint32_t maxPayload = 2 * 1024 * 1024;

static uint32_t get32(const unsigned char *p)
{
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

static void append32(Bytes &buf, uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        buf.push_back(static_cast<unsigned char>(value >> shift));
}

static Bytes words(std::initializer_list<uint32_t> values)
{
    Bytes result;
    for (uint32_t v : values)
        append32(result, v);
    return result;
}

static int checked(int rc, const char *what)
{
    if (rc < 0)
        throw std::runtime_error(std::string(what) + ": " + strerror(errno));
    return rc;
}

struct Handle {
    int fd = -1;
    Handle() = default;
    Handle(const Handle &) = delete;
    ~Handle() { if (fd >= 0) close(fd); }
};

static unsigned attribute(const std::string &dir, const char *file, int base)
{
    std::ifstream in(dir + "/" + file);
    std::string value;
    if (!(in >> value))
        throw std::runtime_error("Missing USB attribute " + dir + "/" + file);
    return std::stoul(value, nullptr, base);
}

static std::vector<std::string> matching(const std::string &path)
{
    glob_t paths{};
    std::vector<std::string> result;
    if (glob(path.c_str(), 0, nullptr, &paths) == 0)
        result.assign(paths.gl_pathv, paths.gl_pathv + paths.gl_pathc);
    globfree(&paths);
    return result;
}

class Link {
    Handle device;
    unsigned epIn = 0, epOut = 0;

    int bulk(unsigned ep, void *data, unsigned size, unsigned timeout)
    {
        usbdevfs_bulktransfer transfer{};
        transfer.ep = ep;
        transfer.len = size;
        transfer.data = data;
        transfer.timeout = timeout;
        return ioctl(device.fd, USBDEVFS_BULK, &transfer);
    }

public:
    bool closed = false;
    void openUsb()
    {
        for (const auto &iface : matching("/sys/bus/usb/devices/*:1.0")) {
            const auto dev = iface.substr(0, iface.rfind(':'));
            if (attribute(dev, "idVendor", 16) != 0x1314)
                continue;
            unsigned product = attribute(dev, "idProduct", 16);
            if (product != 0x1520 && product != 0x1521)
                continue;
            for (const auto &ep : matching(iface + "/ep_*")) {
                if ((attribute(ep, "bmAttributes", 16) & 3) != 2)
                    continue;
                unsigned addr = attribute(ep, "bEndpointAddress", 16);
                if (addr & 0x80) epIn = addr;
                else epOut = addr;
            }
            if (!epIn || !epOut)
                throw std::runtime_error("Missing USB bulk endpoint");
            char path[64];
            snprintf(path, sizeof(path), "/dev/bus/usb/%03u/%03u",
                     attribute(dev, "busnum", 10), attribute(dev, "devnum", 10));
            device.fd = checked(open(path, O_RDWR | O_CLOEXEC), path);
            int index = 0;
            checked(ioctl(device.fd, USBDEVFS_CLAIMINTERFACE, &index), "claim interface 0");
            return;
        }
        throw std::runtime_error("No compatible USB adapter (1314:1520/1521)");
    }

    void acceptRelay()
    {
        Handle server;
        server.fd = checked(socket(AF_INET, SOCK_STREAM, 0), "socket");
        int yes = 1;
        checked(setsockopt(server.fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)), "reuseaddr");
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(5288);
        checked(bind(server.fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)), "bind");
        checked(listen(server.fd, 1), "listen");
        fprintf(stderr, "Waiting for ADB relay on 127.0.0.1:5288\n");
        device.fd = checked(accept(server.fd, nullptr, nullptr), "accept");
        timeval timeout{2, 0};
        checked(setsockopt(device.fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)), "timeout");
    }

    void sendPacket(uint32_t type, const Bytes &payload = {})
    {
        Bytes frame = words({magic, uint32_t(payload.size()), type, ~type});
        frame.insert(frame.end(), payload.begin(), payload.end());
        if (epOut) {
            int n = checked(bulk(epOut, frame.data(), frame.size(), 1000), "USB write");
            if (unsigned(n) != frame.size())
                throw std::runtime_error("Short USB write");
        } else {
            size_t sent = 0;
            while (sent < frame.size()) {
                int n = checked(send(device.fd, frame.data() + sent, frame.size() - sent,
                                     MSG_NOSIGNAL), "relay write");
                if (!n) throw std::runtime_error("Relay closed");
                sent += n;
            }
        }
    }

    // Only a timeout before a new header is idle. Never discard a partial record.
    bool receive(unsigned char *dst, size_t size, bool header)
    {
        size_t pos = 0;
        while (pos < size) {
            bool idle = header && !pos;
            int n;
            if (epIn) {
                n = bulk(epIn, dst + pos, size - pos, idle ? 25 : 1500);
                if (n < 0 && idle && errno == ETIMEDOUT) return false;
            } else {
                pollfd p{device.fd, POLLIN, 0};
                if (checked(poll(&p, 1, idle ? 25 : 1500), "poll") == 0) {
                    if (idle) return false;
                    throw std::runtime_error("Incomplete relay record");
                }
                n = recv(device.fd, dst + pos, size - pos, 0);
            }
            checked(n, "read adapter");
            if (!n && !epIn && idle) {
                closed = true;
                return false;
            }
            if (!n) throw std::runtime_error("Incomplete adapter record");
            pos += n;
        }
        return true;
    }
};

struct VideoMode {
    unsigned width, height;
};

static void configure(Link &link, VideoMode mode)
{
    const std::string dpiFile = "/tmp/screen_dpi";
    Bytes dpi = words({uint32_t(dpiFile.size() + 1)});
    dpi.insert(dpi.end(), dpiFile.begin(), dpiFile.end());
    dpi.push_back(0);
    append32(dpi, 4);
    append32(dpi, 160);
    link.sendPacket(0x99, dpi);
    link.sendPacket(1, words({mode.width, mode.height, 30, 5, 49152, 2, 2}));
    std::string settings = "{\"mediaDelay\":300,\"androidAutoSizeW\":" +
                           std::to_string(mode.width) + ",\"androidAutoSizeH\":" +
                           std::to_string(mode.height) + ",\"syncTime\":" +
                           std::to_string(time(nullptr)) + "}";
    link.sendPacket(0x19, Bytes(settings.begin(), settings.end()));
    for (auto command : {1000u, 25u, 15u, 23u}) // Wi-Fi, 5 GHz, box mic, PCM over USB
        link.sendPacket(8, words({command}));
}

class Touch {
    Handle input;
    input_absinfo x{}, y{};
    bool down = false, sent = false, changed = false;
    bool multitouch = false;
    static uint32_t scaled(const input_absinfo &axis)
    {
        int v = std::max(axis.minimum, std::min(axis.value, axis.maximum));
        return (int64_t(v) - axis.minimum) * 10000 / (int64_t(axis.maximum) - axis.minimum);
    }
public:
    void openDevice(const char *path)
    {
        input.fd = checked(open(path, O_NONBLOCK | O_RDONLY | O_CLOEXEC), path);
        multitouch = ioctl(input.fd, EVIOCGABS(ABS_MT_POSITION_X), &x) == 0 && x.maximum > x.minimum;
        if (!multitouch)
            checked(ioctl(input.fd, EVIOCGABS(ABS_X), &x), "touch X");
        checked(ioctl(input.fd, EVIOCGABS(multitouch ? ABS_MT_POSITION_Y : ABS_Y), &y), "touch Y");
        if (x.maximum <= x.minimum || y.maximum <= y.minimum)
            throw std::runtime_error("Invalid touchscreen range");
    }
    template<typename SendTouch>
    void process(SendTouch sendTouch)
    {
        if (input.fd < 0) return;
        input_event event{};
        for (int i = 0; i < 64; ++i) {
            ssize_t n = read(input.fd, &event, sizeof(event));
            if (n < 0 && errno == EAGAIN) break;
            if (n != sizeof(event)) throw std::runtime_error("Touch device disconnected");
            if (event.type == EV_ABS) {
                if (event.code == (multitouch ? ABS_MT_POSITION_X : ABS_X)) {
                    x.value = event.value;
                    changed = true;
                } else if (event.code == (multitouch ? ABS_MT_POSITION_Y : ABS_Y)) {
                    y.value = event.value;
                    changed = true;
                } else if (event.code == ABS_MT_TRACKING_ID) {
                    down = event.value >= 0;
                }
            } else if (event.type == EV_KEY && event.code == BTN_TOUCH) {
                down = event.value;
            } else if (event.type == EV_SYN && event.code == SYN_REPORT) {
                if (sent != down || (changed && down)) {
                    uint32_t action = !down ? 16 : (sent ? 15 : 14);
                    sendTouch(action, scaled(x), scaled(y));
                    sent = down;
                }
                changed = false;
            }
        }
    }
};

#include "projection-carlife.h"

static void run(Link &link, Touch &touch, Output &output, VideoMode mode)
{
    configure(link, mode);
    auto connectAt = Clock::now() + seconds(1);
    auto heartbeat = Clock::now() + seconds(2);
    auto keyframe = Clock::time_point::max();
    unsigned char header[16];
    Bytes data;
    while (!stopping) {
        auto now = Clock::now();
        if (now >= connectAt) {
            link.sendPacket(8, words({1002}));
            connectAt = Clock::time_point::max();
        }
        if (now >= heartbeat) {
            link.sendPacket(0xaa);
            heartbeat = now + seconds(2);
        }
        if (now >= keyframe) {
            link.sendPacket(8, words({12}));
            keyframe = now + seconds(5);
        }
        touch.process([&](unsigned action, unsigned x, unsigned y) {
            link.sendPacket(5, words({action, x, y, 0}));
        });
        if (!link.receive(header, sizeof(header), true)) {
            if (link.closed) {
                output.reset();
                return;
            }
            continue;
        }
        uint32_t length = get32(header + 4), type = get32(header + 8);
        if (get32(header) != magic || get32(header + 12) != ~type || length > maxPayload)
            throw std::runtime_error("Invalid adapter header");
        data.resize(length);
        link.receive(data.data(), length, false);
        if (type == 2 && length >= 4) {
            unsigned phone = get32(data.data());
            fprintf(stderr, "Phone mode %u (%s)\n", phone,
                    phone == 3 ? "CarPlay" : phone == 5 ? "Android Auto" : "other");
            keyframe = phone == 3 ? now : Clock::time_point::max();
        } else if (type == 4) {
            keyframe = Clock::time_point::max();
            output.reset();
            fprintf(stderr, "Phone disconnected\n");
        } else if (type == 6 && length > 20) {
            output.video(data.data() + 20, length - 20);
        } else if (type == 7 && length > 12) {
            output.audio(get32(data.data()), data.data() + 12, length - 12);
        } else if (type == 0x0d && length) {
            fprintf(stderr, "Bluetooth name: %.*s\n", int(std::min(length, 64u)), data.data());
        }
    }
}

int main(int argc, char **argv)
{
    bool carlife = argc > 1 && !strcmp(argv[1], "--carlife");
    int first = carlife ? 3 : 2;
    VideoMode mode{1920, 1080};
    if (argc > first && !strcmp(argv[first], "--720p")) {
        mode = {1280, 720};
        ++first;
    }
    if (argc < first || argc > first + 1 ||
        (argc > first && argv[first][0] == '-') ||
        (!carlife && strcmp(argv[1], "--relay") && strcmp(argv[1], "--usb"))) {
        fprintf(stderr, "Usage: %s (--relay | --usb | --carlife PHONE_IPV4) [--720p] [/dev/input/eventN]\n", argv[0]);
        return 2;
    }
    struct sigaction action{};
    action.sa_handler = [](int){ stopping = 1; };
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGTERM, &action, nullptr);
    try {
        Link link;
        Touch touch;
        Output output;
        if (argc > first) touch.openDevice(argv[first]);
        if (carlife) {
            carlife_v1::run(argv[2], touch, output, mode);
            return 0;
        }
        if (!strcmp(argv[1], "--usb")) link.openUsb();
        else link.acceptRelay();
        run(link, touch, output, mode);
    } catch (const std::exception &e) {
        if (!stopping) {
            fprintf(stderr, "%s\n", e.what());
            return 1;
        }
    }
    return 0;
}
