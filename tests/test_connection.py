#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Stagelab Coop SCCL
# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileContributor: Ion Reguera <ion@stagelab.coop>

"""How the sender behaves when its connection to Midi Through is made, refused,
or already made by cuems-midiconnector (ClickUp 1amfwm7h80c).

    tests/test_connection.py [--lib PATH] [--send]

It needs /dev/snd/seq and a "Midi Through" port. Without --send it puts no MIDI
on the bus. --send also plays 2 s of timecode and counts what arrives: do not use
it where something follows the timecode.
"""

import argparse
import ctypes
import os
import pathlib
import re
import subprocess
import sys
import time

HERE = pathlib.Path(__file__).resolve().parent
PLAY_SECONDS = 2


def sender(lib, send):
    """Runs in its own process: prints the connections, and what was received."""
    mtc = ctypes.CDLL(lib)
    mtc.MTCSender_create.restype = ctypes.c_void_p
    handle = ctypes.c_void_p(mtc.MTCSender_create())
    print(subprocess.run(['aconnect', '-l'], capture_output=True, text=True).stdout)
    if send:
        dump = subprocess.Popen(['stdbuf', '-oL', 'aseqdump', '-p', '14:0'],
                                stdout=subprocess.PIPE, text=True,
                                # Not the shim: it would race this connection too.
                                env={k: v for k, v in os.environ.items() if k != 'LD_PRELOAD'})
        time.sleep(0.5)
        mtc.MTCSender_play(handle)
        time.sleep(PLAY_SECONDS)
        mtc.MTCSender_stop(handle)
        time.sleep(0.2)
        dump.terminate()
        print('QUARTERS', dump.communicate()[0].count('MTC quarter frame'))
    mtc.MTCSender_release(handle)
    print('RELEASED')


def own_connections(text):
    """The ports our MTCPort sends to."""
    block = re.search(r"^client \d+: 'MtcMaster'.*?(?=^client |\Z)", text, re.M | re.S)
    found = re.search(r'Connecting To: (.*)', block.group(0)) if block else None
    return re.findall(r'\d+:\d+', found.group(1)) if found else []


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('--lib', default=str(HERE.parent / 'libmtcmaster.so.0'))
    args.add_argument('--send', action='store_true')
    args.add_argument('--as-sender', action='store_true', help=argparse.SUPPRESS)
    args = args.parse_args()
    if args.as_sender:
        return sender(args.lib, args.send)

    failures = 0
    # mode, exit code, what stderr must say
    for mode, code, words in (('', 0, None), ('won', 0, 'already connected'),
                              ('elsewhere', 1, 'ERROR'), ('refused', 1, 'ERROR')):
        env = dict(os.environ, LD_PRELOAD=str(HERE / 'connect_shim.so'), CUEMS_SHIM=mode)
        argv = [sys.executable, __file__, '--as-sender', '--lib', args.lib]
        done = subprocess.run(argv + ['--send'] * args.send, env=env,
                              capture_output=True, text=True)
        wrong = []
        if done.returncode != code:
            wrong.append(f'exit {done.returncode}, expected {code}')
        if words and words not in done.stderr:
            wrong.append(f'stderr does not say "{words}"')
        if words is None and 'already connected' in done.stderr:
            wrong.append('it speaks of a connection nobody made')
        if code == 0:
            if own_connections(done.stdout) != ['14:0']:
                wrong.append(f'connected to {own_connections(done.stdout)}, expected once to 14:0')
            if 'RELEASED' not in done.stdout:
                wrong.append('it did not finish')
            if args.send:
                # 25 fps, 4 quarter frames each. Twice as many = delivered twice.
                got = int((re.search(r'QUARTERS (\d+)', done.stdout) or [0, 0])[1])
                print(f'  {got} quarter frames in {PLAY_SECONDS} s')
                if not 0.95 < got / (PLAY_SECONDS * 100) < 1.05:
                    wrong.append(f'{got} quarter frames, expected about {PLAY_SECONDS * 100}')
        print(f'{"FAIL" if wrong else "ok  "} {mode or "free"}' + ''.join(f'\n     {w}' for w in wrong))
        failures += bool(wrong)
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
