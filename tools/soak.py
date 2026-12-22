#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LILY's soak: MINUTES of random play (every key, button and knob, MIDI in, saves, reboots) as a host scenario on
stdout. The simulator (under the sanitizers in CI) must not crash, and at the end LILY must still play.

  python3 tools/soak.py --minutes 10 --seed 7 > /tmp/soak.txt
  app/build/host/lily_host /tmp/soak.txt /tmp/soak
"""
import argparse
import random

BUTTONS = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"]
ENCODERS = ["SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=5.0)
    ap.add_argument("--seed", type=int, default=7)
    a = ap.parse_args()
    rnd = random.Random(a.seed)
    out, ms, end = ["wait 600"], 600, a.minutes * 60000
    while ms < end:
        r = rnd.random()
        if r < 0.25:                     # white keys, one to eight, held a while
            ks = rnd.sample(range(16), rnd.choice([1, 1, 1, 2, 3, 8]))
            hold = rnd.choice([30, 300, 1500])
            out += [f"key w{k} down {rnd.randint(1, 127)}" for k in ks] + [f"wait {hold}"]
            if rnd.random() < 0.3:
                out.append(f"tap {rnd.choice(BUTTONS)}")
            out += [f"key w{k} up" for k in ks]
            ms += hold
        elif r < 0.37:                   # an effect, sometimes two
            ks, hold = rnd.sample(range(11), rnd.choice([1, 1, 2])), rnd.randint(50, 2500)
            out += [f"key b{k} down" for k in ks] + [f"wait {hold}"] + [f"key b{k} up" for k in ks]
            ms += hold
        elif r < 0.60:
            out.append(f"tap {rnd.choice(BUTTONS)}")
        elif r < 0.68:                   # a button held
            b, hold = rnd.choice(BUTTONS), rnd.choice([600, 1700, 2300])
            out += [f"press {b}", f"wait {hold}", f"release {b}"]
            ms += hold
        elif r < 0.90:
            e = rnd.choice(ENCODERS)
            out.append(f"turn {e} {rnd.choice([-1, 1]) * rnd.choice([1, 1, 2, 8, 30])} {rnd.choice([10, 80])}")
        elif r < 0.97:
            out.append(f"midi {rnd.choice(['USB', 'TRS'])} {rnd.choice([0x80, 0x90, 0x90, 0xB0, 0xC0, 0xE0]) | rnd.randrange(16):02X} "
                       f"{rnd.randrange(128):02X} {rnd.randrange(128):02X}")
        elif r < 0.975:
            out.append("reboot")
        else:
            out.append(f"master {rnd.choice([0, 900, 4096])}")
        w = rnd.choice([5, 20, 100, 400, 900])
        out.append(f"wait {w}")
        ms += w
    # everything let go, the first landscape as it came: it plays
    for k in range(11):
        out.append(f"key b{k} up")
    out += ["reboot", "wait 3000", "press HOME", "wait 2200", "release HOME", "wait 9000", "expect run 1", "expect fx 0",
            "expect hold 0", "expect level >20", ""]
    print("\n".join(out))


main()
