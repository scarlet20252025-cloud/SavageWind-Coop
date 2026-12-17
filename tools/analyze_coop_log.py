#!/usr/bin/env python3
"""Summarize the co-op lines of a Savage Wind Co-op log (read-only).
Usage: python tools/analyze_coop_log.py "E:\\Games\\...\\Co-op\\play\\savagewind.log"
"""
import re
import sys

PATTERNS = {
    "crashes": r"access violation|exception c0000005|FATAL|exited, code",
    "crate_drop": r"TBOXDROP|break: .*TBox_|drops: picked up|standalone rupees|share from the other player: standalone|enemyloot: .*Rupee",
    "session_kills": r"session kills:",
    "lynels": r"Enemy_Lynel|this side runs it now|ewloose:",
    "look_crash": r"LOOKCRASH|Dm_CoopM_Armor_002|co-op look:|Linkle",
    "network": r"host lost|no state packet|wrong room code|relay drops|no challenge",
}

def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    try:
        data = open(sys.argv[1], "rb").read().decode("utf-8", "replace")
    except OSError as e:
        print("cannot read:", e)
        return 1
    lines = data.splitlines()
    for name, pat in PATTERNS.items():
        rx = re.compile(pat, re.I)
        hits = [l[:240] for l in lines if rx.search(l)]
        print(f"== {name}: {len(hits)}")
        for l in hits[-8:]:
            print("  " + l)
    print("== total lines:", len(lines))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
