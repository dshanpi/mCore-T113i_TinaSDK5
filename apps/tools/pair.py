"""Validate a data-interface MAC address for rawpair.py."""
import re


def mac(value):
    value = value.lower()
    if (not re.fullmatch(r"[0-9a-f]{2}(:[0-9a-f]{2}){5}", value)
            or int(value[:2], 16) & 1 or value == "00:00:00:00:00:00"):
        raise ValueError("Expected a unicast MAC")
    return value
