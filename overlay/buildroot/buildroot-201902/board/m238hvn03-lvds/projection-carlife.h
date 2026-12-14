#pragma once

// Legacy six-socket CarLife protocol. See docs/projection.md for wire references.
// This client connects only to a user-specified IPv4 address.
namespace carlife_v1 {
static void varint(Bytes &out, unsigned n)
{
    while (n >= 128) {
        out.push_back((n & 127) | 128);
        n >>= 7;
    }
    out.push_back(n);
}

static Bytes numbers(std::initializer_list<unsigned> fields)
{
    Bytes out;
    unsigned tag = 8;
    for (unsigned value : fields) {
        varint(out, tag);
        varint(out, value);
        tag += 8;
    }
    return out;
}

static void stringField(Bytes &out, unsigned field, const std::string &s)
{
    varint(out, field * 8 + 2);
    varint(out, s.size());
    out.insert(out.end(), s.begin(), s.end());
}

// The negotiated integers are nonnegative protobuf int32 fields.
static unsigned readInt(const Bytes &data, size_t &offset)
{
    unsigned value = 0;
    for (unsigned shift = 0; offset < data.size() && shift <= 28; shift += 7) {
        unsigned c = data[offset++];
        if (shift == 28 && c > 7) break;
        value |= (c & 127) << shift;
        if (c < 128) return value;
    }
    throw std::runtime_error("Invalid CarLife integer");
}

static unsigned field(const Bytes &data, unsigned number)
{
    size_t i = 0;
    while (i < data.size()) {
        unsigned key = readInt(data, i);
        if (!key || (key & 7) != 0) throw std::runtime_error("Unexpected CarLife field");
        unsigned value = readInt(data, i);
        if ((key >> 3) == number) return value;
    }
    throw std::runtime_error("Missing CarLife field");
}

static void sendMessage(int fd, unsigned type, const Bytes &payload = {})
{
    if (payload.size() > 65535) throw std::runtime_error("Oversized CarLife command");
    uint32_t header[] = {htonl(uint32_t(payload.size()) << 16), htonl(type)};
    Bytes bytes(8);
    memcpy(bytes.data(), header, 8);
    bytes.insert(bytes.end(), payload.begin(), payload.end());
    size_t off = 0;
    while (off < bytes.size()) {
        int n = checked(send(fd, bytes.data() + off, bytes.size() - off, MSG_NOSIGNAL), "CarLife send");
        if (!n) throw std::runtime_error("CarLife write closed");
        off += n;
    }
}

static bool receive(int fd, void *dst, size_t size, bool header)
{
    size_t pos = 0;
    while (pos < size) {
        int n = checked(recv(fd, static_cast<unsigned char *>(dst) + pos, size - pos, 0), "CarLife recv");
        if (!n) {
            if (!pos && header) return false;
            throw std::runtime_error("Truncated CarLife message");
        }
        pos += n;
    }
    return true;
}

static unsigned pcmFormat(const Bytes &data)
{
    unsigned hz = field(data, 1), channels = field(data, 2), bits = field(data, 3);
    if (bits != 16 && bits != 2) return 0; // bit count or Android PCM_16BIT
    if (channels == 2 || channels == 12) {
        if (hz == 44100) return 1;
        if (hz == 48000) return 4;
        if (hz == 16000) return 7;
    } else if (channels == 1 || channels == 4) {
        if (hz == 8000) return 3;
        if (hz == 16000) return 5;
        if (hz == 24000) return 6;
    }
    return 0;
}

static void run(const char *ip, Touch &touch, Output &output, VideoMode mode)
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1)
        throw std::runtime_error("Expected phone IPv4 address");
    const uint16_t ports[] = {7240, 8240, 9240, 9241, 9242, 9340};
    Handle channel[6];
    pollfd fds[6]{};
    for (unsigned i = 0; i < 6; ++i) {
        addr.sin_port = htons(ports[i]);
        int fd = channel[i].fd = checked(socket(AF_INET, SOCK_STREAM, 0), "CarLife socket");
        timeval limit{3, 0};
        checked(setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit)), "send timeout");
        checked(setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit)), "receive timeout");
        fprintf(stderr, "CarLife connecting to %s:%u\n", ip, ports[i]);
        checked(connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)), "CarLife connect");
        fds[i].fd = fd;
        fds[i].events = POLLIN;
    }
    int cmd = fds[0].fd;
    unsigned width = mode.width, height = mode.height, audio[] = {0, 0, 0, 0};
    enum { Version, Encoder, Streaming } state = Version;
    auto deadline = Clock::now() + seconds(15);
    sendMessage(cmd, 0x18001, numbers({1, 0}));
    Bytes data;
    while (!stopping) {
        if (state != Streaming && Clock::now() > deadline)
            throw std::runtime_error("CarLife v1 negotiation timed out");
        if (state == Streaming) {
            touch.process([&](unsigned action, unsigned x, unsigned y) {
                unsigned type = action == 14 ? 0x68002 : action == 15 ? 0x68004 : 0x68003;
                sendMessage(fds[5].fd, type, numbers({x * (width - 1) / 10000, y * (height - 1) / 10000}));
            });
        }
        if (!checked(poll(fds, 6, 20), "CarLife poll")) continue;
        for (unsigned i = 0; i < 6; ++i) {
            if (!fds[i].revents) continue;
            bool shortHeader = i == 0 || i == 5;
            uint32_t header[3]{};
            if (!receive(fds[i].fd, header, shortHeader ? 8 : 12, true)) {
                fprintf(stderr, "CarLife port %u closed\n", ports[i]);
                if (state != Streaming) throw std::runtime_error("CarLife negotiation interrupted");
                output.reset();
                return;
            }
            unsigned length = ntohl(header[0]) >> (shortHeader ? 16 : 0);
            unsigned type = ntohl(header[shortHeader ? 1 : 2]);
            if (length > maxPayload) throw std::runtime_error("Oversized CarLife message");
            data.resize(length);
            receive(fds[i].fd, data.data(), length, false);
            if (!i) {
                if (type == 0x10049 || type == 0x1004b)
                    throw std::runtime_error("CarLife authentication requires vendor integration");
                if (type == 0x10002 && state == Version) {
                    if (field(data, 1) != 1) throw std::runtime_error("CarLife v1 version rejected");
                    Bytes info;
                    stringField(info, 1, "Linux");
                    stringField(info, 2, "T113-i");
                    stringField(info, 14, "M238HVN03");
                    sendMessage(cmd, 0x18003, info);
                    sendMessage(cmd, 0x18007, numbers({width, height, 30}));
                    state = Encoder;
                } else if (type == 0x10008 && state == Encoder) {
                    width = field(data, 1);
                    height = field(data, 2);
                    if (!width || !height || width > 1920 || height > 1080)
                        throw std::runtime_error("Unsupported CarLife resolution");
                    sendMessage(cmd, 0x18009);
                    state = Streaming;
                    fprintf(stderr, "CarLife v1 encoder started: %ux%u\n", width, height);
                }
            } else if (state == Streaming) {
                if (i == 1 && type == 0x20001) output.video(data.data(), length);
                if (i == 2 || i == 3) {
                    if (type == (i == 2 ? 0x30001u : 0x40001u)) {
                        audio[i] = pcmFormat(data);
                        if (!audio[i]) fprintf(stderr, "Unsupported PCM on %u\n", ports[i]);
                    } else if (type == (i == 2 ? 0x30002u : 0x40002u)) {
                        audio[i] = 0;
                    } else if (type == (i == 2 ? 0x30006u : 0x40003u) && audio[i] && length) {
                        output.audio(audio[i], data.data(), length);
                    }
                }
            }
        }
    }
}
} // namespace carlife_v1
