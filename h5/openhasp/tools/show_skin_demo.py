#!/usr/bin/env python3
"""Send a static NanoELS display snapshot over the controller-side USB UART."""

import argparse
import json
from pathlib import Path
import time

import serial


SKINS = Path(__file__).resolve().parents[1] / "skins"
VALUES = {
    "bStatus": "ON", "bMode": "TURN", "tPitch": "1.25", "bMeasure": "MM",
    "tStepVal": "0.05", "tRPMVal": "850", "tTurnsVal": "12.4",
    "tAngleVal": "245.00°",
    "tX": "-0.125", "tXUp": "1.000", "tXDown": "-1.000",
    "tY": "0.000", "tYUp": "2.000", "tYDown": "-2.000",
    "tZ": "12.450", "tZLeft": "0.000", "tZRight": "25.000",
    "t3": "Turning pass 3/8",
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--skin", choices=sorted(p.name for p in SKINS.iterdir() if p.is_dir()),
                        default="nanoels-h5-default", help="skin already installed on the panel")
    parser.add_argument("--port", default="/dev/cu.usbserial-A70043SI")
    parser.add_argument("--baud", type=int, default=115200)
    args = parser.parse_args()
    records = [json.loads(line) for line in (SKINS / args.skin / "pages.jsonl").read_text().splitlines() if line.strip()]
    names = {item.get("comment") for item in records if item.get("page") == 1 and not item.get("hidden")}
    values = dict(VALUES)
    if args.skin == "modern-teal":
        values.update(bStatus="SYN", bMode="THREAD", tPitch="1.25", bMeasure="mm",
                      tStepVal="   0.010", tStepUnit="mm", tX="  23.850", tZ="-194.160",
                      tXUp="  25.000", tXDown="  10.000", tZLeft="-195.000", tZRight="  15.000",
                      tRPMVal="30.0CM",
                      t3="Pass 3/8\nMulti-start thread 1/3\nWaiting for Start")
    elif args.skin == "classic-large-readout":
        # Match NanoELS's padded, three-decimal position fields. Button
        # captions and arrow graphics belong to the skin.
        values.update(bStatus="OFF", bMode="THREAD", tPitch="1.25", bMeasure="mm",
                      tStepVal="0.01", tRPMVal=">30.0CM", tX="  37.850", tZ="-246.500",
                      tXUp="000.00", tXDown="000.00", tZLeft="000.00", tZRight="000.00",
                      t3="no SSID available")

    # Only the emulated controller adapter is needed. The panel's console
    # adapter can stay connected; this script never opens or resets it.
    uart = serial.Serial(port=None, baudrate=args.baud, timeout=0.2, write_timeout=2,
                         xonxoff=False, rtscts=False, dsrdtr=False)
    uart.dtr = False
    uart.rts = False
    uart.port = args.port
    uart.open()
    with uart:
        for command in ["bkcmd=0", "page 0"] + [
            f"{name}.txt={json.dumps(value, ensure_ascii=False)}"
            for name, value in values.items() if name in names
        ]:
            uart.write(command.encode("utf-8") + b"\xff\xff\xff")
            uart.flush()
            time.sleep(0.05)
    print(f"Sent {args.skin} demo snapshot to {args.port}. The display will remain static for capture.")


if __name__ == "__main__":
    main()
