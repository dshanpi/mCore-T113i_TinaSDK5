#!/usr/bin/env python3
"""Import the public mCore-T113iW workbook without inventing missing mux data.

Requires openpyxl. Run from anywhere after placing the original XLSX/PDF in
docs/public/hardware, or pass --xlsx and --pdf. This script does not download,
modify or execute the source workbook, and preserves original cell strings.
"""
from __future__ import annotations

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
from urllib.parse import quote

from openpyxl import load_workbook

DOCS = Path(__file__).resolve().parents[1]
RESOURCE_BASE = "https://dl.100ask.net/Hardware/MPU/mCore-T113iW/"
MODES = [2, 3, 4, 5, 6, 7, 8, 14]


def source_record(path: Path, filename: str, local_name: str, kind: str) -> dict:
    return {
        "kind": kind,
        "filename": filename,
        "url": RESOURCE_BASE + quote(filename),
        "localPath": "hardware/" + local_name,
        "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
        "bytes": path.stat().st_size,
    }


def classify(signal: str | None, gpio: str | None) -> str:
    """Search categories only; these do not specify electrical direction."""
    if gpio:
        return "gpio"
    if signal == "GND":
        return "ground"
    if signal and any(x in signal for x in ("VBUS", "VCC", "LDOA_OUT", "VDD-")):
        return "power"
    if signal and signal.startswith("USB"):
        return "usb"
    if signal and any(x in signal for x in (
        "FMIN", "MIC", "MBIAS", "HBIAS", "HPOUT", "HP-DET", "LINE", "TV", "ADC", "TP-"
    )):
        return "analog"
    if signal in (None, "未标注"):
        return "unmarked"
    return "system"


def functions(row: tuple, offset: int) -> list[dict]:
    return [{"mode": mode, "name": row[offset + i]} for i, mode in enumerate(MODES)]


def sheet_metadata(sheet) -> dict:
    rows = list(sheet.values)
    return {
        "name": sheet.title,
        "title": rows[1][0],
        "headers": list(rows[6]),
        "notes": [cell for row in rows[2:5] for cell in row if cell is not None],
        "headerRow": 7,
        "firstDataRow": 8,
        "rowCount": len(rows) - 7,
    }


def import_workbook(xlsx: Path, pdf: Path) -> dict:
    workbook = load_workbook(xlsx, data_only=True, read_only=True)
    if workbook.sheetnames != ["J1引脚表", "板内未引出GPIO"]:
        raise ValueError("Workbook sheets changed; review the importer before regenerating")
    external, internal = workbook.worksheets
    if [cell.value for cell in external[7]][4:12] != [f"Function{m}" for m in MODES]:
        raise ValueError("J1 function columns changed")
    if [cell.value for cell in internal[7]][3:11] != [f"Function{m}" for m in MODES]:
        raise ValueError("Internal GPIO function columns changed")

    pins = []
    for row_number, row in enumerate(external.iter_rows(min_row=8, values_only=True), 8):
        number, raw_gpio, original, normalized = row[:4]
        gpio = raw_gpio if isinstance(raw_gpio, str) and re.fullmatch(r"P[A-Z]\d+", raw_gpio) else None
        signal = original if original != "未标注" or not gpio else gpio
        note = []
        if row[12] == "源表未列出":
            note.append("Excel 的复用源表未列出该 GPIO；空白不能解释为该引脚没有复用功能。")
        if original == "未标注":
            note.append("原工程功能栏为“未标注”，不等同于 NC 或可任意使用。")
        pins.append({
            "id": f"j1-{number}",
            "number": number,
            "connector": "J1",
            "signal": signal,
            "originalSignal": original,
            "normalizedSignal": normalized,
            "rawGpio": raw_gpio,
            "type": classify(signal, gpio),
            "socPin": gpio,
            "cpuBall": None,
            "bank": gpio[:2] if gpio else None,
            "functions": functions(row, 4),
            "matchStatus": row[12],
            "note": " ".join(note),
            "sourceSheet": external.title,
            "sourceRow": row_number,
        })

    internal_pins = []
    for row_number, row in enumerate(internal.iter_rows(min_row=8, values_only=True), 8):
        gpio, ball, signal = row[:3]
        if not re.fullmatch(r"P[A-Z]\d+", gpio):
            raise ValueError(f"Invalid GPIO at {internal.title}!A{row_number}")
        note = "源表列为板内未引出到 J1 的 GPIO，工程网名不代表当前系统的实际复用状态。"
        if row[11] == "源表未列出":
            note += " Excel 的复用源表未列出该 GPIO。"
        internal_pins.append({
            "id": f"internal-{gpio.lower()}",
            "number": None,
            "connector": None,
            "signal": signal,
            "originalSignal": signal,
            "normalizedSignal": None,
            "rawGpio": gpio,
            "type": "gpio",
            "socPin": gpio,
            "cpuBall": ball,
            "bank": gpio[:2],
            "functions": functions(row, 3),
            "matchStatus": row[11],
            "note": note,
            "sourceSheet": internal.title,
            "sourceRow": row_number,
        })

    if [p["number"] for p in pins] != list(range(1, 141)):
        raise ValueError("Expected exactly J1.1 through J1.140, in order")
    if len(internal_pins) != 26 or len({p["socPin"] for p in internal_pins}) != 26:
        raise ValueError("Expected 26 unique internal GPIO rows")
    external_gpio = {p["socPin"] for p in pins if p["socPin"]}
    if external_gpio.intersection(p["socPin"] for p in internal_pins):
        raise ValueError("A GPIO is marked both exported and internal")

    return {
        "schemaVersion": 1,
        "title": external.cell(2, 1).value,
        "connector": "J1",
        "pinCount": len(pins),
        "internalPinCount": len(internal_pins),
        "sources": [
            source_record(xlsx, "DshanPI-mCore-T113iW核心板引脚表_含复用功能.xlsx", "mcore-t113iw-pinout.xlsx", "workbook"),
            source_record(pdf, "DshanPI-mCore-T113iW_SCH_V1.pdf", "mcore-t113iw-core-v1.pdf", "schematic"),
        ],
        "sheets": [sheet_metadata(external), sheet_metadata(internal)],
        "notes": [
            "J1 焊盘号、GPIO 名和 CPU 球位为三种不同编号。",
            "Function2～8、Function14 按 Excel 原值收录；null 表示原单元格空白，未补造缺失功能。",
            "仅使用表中列出的模式；工程网名不是当前设备树配置，也不表示该功能已实测。",
            "type 是按源信号名生成的检索分类，不代表输入输出方向、电压等级或空闲状态。",
            "核心板原理图第 4 页 J1 为 140P 逻辑符号；照片正面朝向已另按 35、70、105、140 丝印核对，不直接照搬符号的画图朝向。",
            "原理图第 5 页仍使用 XR829MQ 器件名；当前实物照片及系统记录为 AW869C / AIC8800D80，不据旧器件名改写当前配置。",
        ],
        "verification": {
            "kind": "source-import-and-schematic-spot-check",
            "schematicPage": 4,
            "schematicLabel": "T113-i CORE 140P / T113I_CORE_140P / 31.9*31.9",
            "checkedGroups": ["UART0 J1.7/8", "DSI J1.37-46", "USB J1.83-86", "TF J1.102-108", "GND J1.109/110/134", "VCC J1.111/112", "CTP J1.119/120", "RPI I2C J1.138/139"],
            "externalMatchStatusCounts": dict(Counter(p["matchStatus"] for p in pins)),
            "internalMatchStatusCounts": dict(Counter(p["matchStatus"] for p in internal_pins)),
            "externalMissingMux": [p["socPin"] for p in pins if p["matchStatus"] == "源表未列出"],
            "scope": "完整逐单元格导入 Excel；按 PDF 第 4 页抽查关键网络。未完成 PCB 连通性或全部复用模式的实板验证。",
            "photoOrientation": "已目视核对原始正面照片：右上角 35、左上角 70、左下角 105、右下角 140；右侧下端为 1。",
        },
        "photoLayout": {
            "image": "images/mcore-t113iw-core-board.png",
            "view": "front",
            "reference": "照片朝向保持不变，以四角丝印和 J1 连续编号定位。",
            "sides": [
                {"id": "right", "from": 1, "to": 35, "direction": "bottom-to-top"},
                {"id": "top", "from": 36, "to": 70, "direction": "right-to-left"},
                {"id": "left", "from": 71, "to": 105, "direction": "top-to-bottom"},
                {"id": "bottom", "from": 106, "to": 140, "direction": "left-to-right"},
            ],
        },
        "pins": pins,
        "internalPins": internal_pins,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--xlsx", type=Path, default=DOCS / "public/hardware/mcore-t113iw-pinout.xlsx")
    parser.add_argument("--pdf", type=Path, default=DOCS / "public/hardware/mcore-t113iw-core-v1.pdf")
    parser.add_argument("--output", type=Path, default=DOCS / "data/core-pinout.json")
    args = parser.parse_args()
    payload = import_workbook(args.xlsx, args.pdf)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Imported {payload['pinCount']} J1 pads and {payload['internalPinCount']} internal GPIOs into {args.output}")


if __name__ == "__main__":
    main()
