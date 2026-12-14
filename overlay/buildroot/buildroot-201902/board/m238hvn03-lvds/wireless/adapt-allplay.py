#!/usr/bin/env python3
"""Apply TEST PLUS WLAN metadata to the pinned, disposable AllPlay sources."""
from pathlib import Path

path = Path('core/projection/carplay/iap2/wireless_client.cpp')
source = path.read_text()
needle = '    Params cfg;\n    cfg.str(1, cfg_.ssid);'
assert source.count(needle) == 1, 'Unexpected AllPlay Wi-Fi configuration implementation'
source = source.replace('#include <cstdio>', '#include <cstdio>\n#include <fstream>')
source = source.replace(needle, '''    Params cfg;
    std::ifstream ap("/sys/class/net/wlan0/address");
    std::string bssid;
    ap >> bssid;
    auto address = macBytes(bssid);
    if (address.size() == 6) cfg.bytes(0, address);
    log("Wi-Fi hint: channel=" + std::to_string(cfg_.channel) +
        " BSSID-bytes=" + std::to_string(address.size()));
    cfg.str(1, cfg_.ssid);''')
needle = '        log("iAP2 rx=0x4300 CarPlayAvailability body=" + hex);\n        sendStartSession();'
assert source.count(needle) == 1, 'Unexpected AllPlay availability implementation'
source = source.replace(needle, '''        log("iAP2 rx=0x4300 CarPlayAvailability body=" + hex);
        const Param* wireless = findParam(params, 1);
        std::vector<Param> fields;
        if (wireless) parseParams(wireless->payload.data(), wireless->payload.size(), &fields);
        const Param* availability = findParam(fields, 0);
        bool valid = false;
        const uint8_t available = availability ? paramU8(*availability, &valid) : 0;
        if (!valid || available != 1) {
            log("Phone reports wireless CarPlay unavailable; not starting a session");
            break;
        }
        sendStartSession();''')
path.write_text(source)
