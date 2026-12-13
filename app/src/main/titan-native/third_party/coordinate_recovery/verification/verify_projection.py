#!/usr/bin/env python3
"""Compare projection against original ARM64 arithmetic and branch instructions.
Only mapped input/global state is supplied; no drawing, process, network or
device access is executed. Core projection and clip_w require no hooks.
"""
import argparse
import hashlib
import json
import math
import pathlib
import random
import struct
import subprocess
import sys
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_CODE
from unicorn.arm64_const import *
from elftools.elf.elffile import ELFFile

P = lambda f, *v: struct.pack('<' + f, *v)
U = lambda f, b: struct.unpack('<' + f, b)
F = lambda x: U('f', P('f', x))[0]


class ProjectionOracle:
    def __init__(self, path):
        self.u = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        self.u.mem_map(0, 0x310000)
        with open(path, 'rb') as f:
            for segment in ELFFile(f).iter_segments():
                if segment['p_type'] == 'PT_LOAD':
                    self.u.mem_write(segment['p_vaddr'], segment.data())
        self.u.mem_map(0x1000000, 0x200000)
        self.u.mem_map(0x2000000, 0x400000)
        self.u.mem_map(0x3000000, 0x1000)
        self.stops = set()
        self.u.hook_add(UC_HOOK_CODE, self.hook)

    def hook(self, u, pc, size, data):
        if pc in self.stops:
            u.emu_stop()

    def s(self, index, value=None):
        if value is not None:
            self.u.reg_write(UC_ARM64_REG_S0 + index, U('I', P('f', value))[0])
        return P('I', self.u.reg_read(UC_ARM64_REG_S0 + index))

    def run(self, case):
        u = self.u
        kind = case['kind']
        u.mem_write(0x302F50, P('16f', *case['matrix']))
        u.mem_write(0x302F90, P('ff', case['hw'], case['hh']))
        u.mem_write(0x3031E0, P('3f', *case['position']))
        u.reg_write(UC_ARM64_REG_SP, 0x11FE000)
        u.reg_write(UC_ARM64_REG_X29, 0x11FF000)
        u.reg_write(UC_ARM64_REG_FPCR, 0)
        u.reg_write(UC_ARM64_REG_FPSR, 0)
        if kind == 0:
            for i, value in enumerate((*case['position'], case['w'])):
                self.s(i, value)
            u.reg_write(UC_ARM64_REG_X0, 0x302F50)
            u.reg_write(UC_ARM64_REG_LR, 0x3000000)
            start = 0x25C058
            self.stops = {0x3000000}
        else:
            start = 0x25D3D0
            u.reg_write(UC_ARM64_REG_X19, 0x3031E0)
            if kind == 1:
                self.stops = {0x25D400}
            else:
                # Enter immediately after unrelated status/name formatting.
                # This stage assumes the entity's valid flags and position
                # range already passed the preceding 0x25D2E8..0x25D350 block.
                u.reg_write(UC_ARM64_REG_X20, 0x302F50)
                u.reg_write(UC_ARM64_REG_X24, 0x2000000)
                u.reg_write(UC_ARM64_REG_X21, 0x7F7FFFFF)
                u.reg_write(UC_ARM64_REG_X26, 0x7F800000)
                u.mem_write(0x11FF000 - 0xBC, b'\x00')  # skip distance-only branch
                self.s(8, -5.0)
                self.s(9, 7.0)
                self.s(15, 0.0)
                u.mem_write(0x2000000, bytes(280))
                u.mem_write(0x2000000 + 0x18, P('3f', *case['position']))
                u.mem_write(0x2000000 + 0x24, P('45f', *sum(case['bones'], ())))
                # The runtime relocation table is initialized with dedicated
                # destinations for bone[1..14]. Original pointer stores execute.
                u.mem_write(0x2F4A58, P('14Q', *[0x2010000 + 8*i for i in range(14)]))
                self.stops = {0x25D2DC, 0x25D6B4}
        u.emu_start(start, 0x3000004, count=10000)
        pc = u.reg_read(UC_ARM64_REG_PC)
        if pc not in self.stops:
            raise RuntimeError(f'instruction budget exhausted at {pc:x}')
        if kind == 0:
            return self.s(0) + self.s(1)
        if kind == 1:
            return self.s(6)
        if pc == 0x25D2DC:
            return b'\x00'
        bones = bytes(u.mem_read(0x303138, 8)) + bytes(u.mem_read(0x2010000, 112))
        # depth, center, foot, top are stored contiguously in original globals.
        result = b'\x01' + bones + bytes(u.mem_read(0x303098, 16))
        result += self.s(14) + self.s(13) + self.s(12)
        result += bytes(u.mem_read(0x11FE000 + 0x90, 4))
        return result


def make_cases():
    rng = random.Random(0x25C058)
    cases = []
    identity = [float(i % 5 == 0) for i in range(16)]
    def add(kind, label, m=None, p=(100., 200., 300.), w=1., hw=960., hh=540., bones=None):
        cases.append(dict(kind=kind, label=label, matrix=m or identity,
                          position=tuple(p), w=w, hw=hw, hh=hh,
                          bones=bones or [tuple(p)]*15))
    for i in range(700):
        m = [F(rng.uniform(-2, 2)) for _ in range(16)]
        p = tuple(F(rng.uniform(-50000, 50000)) for _ in range(3))
        w = F(rng.uniform(-50000, 50000))
        hw, hh = F(rng.uniform(100, 4000)), F(rng.uniform(100, 4000))
        add(0, f'project-random-{i}', m, p, w, hw, hh)
        add(1, f'clip-random-{i}', m, p)
        bones = [tuple(F(c + rng.uniform(-100, 100)) for c in p) for _ in range(15)]
        add(2, f'entity-random-{i}', m, p, w, hw, hh, bones)
    for i, w in enumerate([0., -0., F(.001), F(-.001), F(.000999),
                           float('inf'), -float('inf')]):
        add(0, f'explicit-w-{i}', w=w)
        m = identity.copy(); m[15] = w
        add(2, f'entity-w-{i}', m=m)
    for p in [(0., 0., 0.), (-0., -0., -0.), (1e-30, -1e-30, 0.),
              (100., 200., -50000.), (1e30, -1e30, 1e30)]:
        add(0, f'position-{p}', p=p)
        add(1, f'clip-position-{p}', p=p)
        add(2, f'entity-position-{p}', p=p)
    for i in range(15):
        bones = [(100., 200., 300.)]*15
        bones[i] = (float('nan'), 0., 0.)
        add(2, f'invalid-bone-{i}', bones=bones)
    return cases


def encode(cases):
    result = P('I', len(cases))
    for c in cases:
        result += P('B22f', c['kind'], *c['matrix'], *c['position'], c['w'], c['hw'], c['hh'])
        if c['kind'] == 2:
            result += P('45f', *sum(c['bones'], ()))
    return result


def decode(raw, cases):
    offset = 0
    results = []
    for c in cases:
        size = 8 if c['kind'] == 0 else 4 if c['kind'] == 1 else 153 if raw[offset] else 1
        results.append(raw[offset:offset+size])
        offset += size
    assert offset == len(raw), (offset, len(raw))
    return results


def equivalent_bytes(original, rebuilt):
    # Host and ARM NaN payload/sign propagation need not agree. Classify only
    # NaN fields for that exceptional case; all other floats compare bitwise.
    if original == rebuilt:
        return True, False
    if len(original) != len(rebuilt):
        return False, False
    offset = 1 if len(original) in (1, 153) else 0
    if original[:offset] != rebuilt[:offset]:
        return False, False
    for i in range(offset, len(original), 4):
        a, b = original[i:i+4], rebuilt[i:i+4]
        if a == b:
            continue
        if not (math.isnan(U('f', a)[0]) and math.isnan(U('f', b)[0])):
            return False, False
    return True, True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('sample'); ap.add_argument('--runner', required=True)
    ap.add_argument('--report')
    args = ap.parse_args()
    sha = hashlib.sha256(pathlib.Path(args.sample).read_bytes()).hexdigest()
    assert sha == '505f0048dd0dc52d4105dc952e353de8b9a0e7611242021694e9716ed4f4e784'
    cases = make_cases()
    native = decode(subprocess.check_output([args.runner], input=encode(cases)), cases)
    oracle = ProjectionOracle(args.sample)
    failures = []; nan_equivalent = 0
    for case, actual in zip(cases, native):
        expected = oracle.run(case)
        ok, nan_only = equivalent_bytes(expected, actual)
        nan_equivalent += int(nan_only)
        if not ok:
            mismatch = next((i for i,(a,b) in enumerate(zip(expected, actual)) if a != b), -1)
            failures.append(dict(label=case['label'], kind=case['kind'], first_byte=mismatch,
                                 original_hex=expected.hex(), rebuilt_hex=actual.hex()))
    report = dict(sample_sha256=sha, cases=len(cases),
                  counts={str(k): sum(c['kind']==k for c in cases) for k in (0,1,2)},
                  failed=len(failures), failures=failures[:5],
                  nan_payload_only_cases=nan_equivalent,
                  comparison='byte-exact finite results and branch outcomes; NaN payload/sign classified only',
                  entrypoints={'project_with_w':'0x25C058..0x25C0AC',
                               'clip_w':'0x25D3D0..0x25D400',
                               'entity_projection':'0x25D3D0..0x25D6B4'},
                  substitutions=[],
                  scope='Entity stage starts after position/flag validation; self-distance branch disabled; no drawing executed')
    print(json.dumps(report, indent=2))
    if args.report:
        pathlib.Path(args.report).write_text(json.dumps(report, indent=2)+'\n')
    return bool(failures)


if __name__ == '__main__':
    sys.exit(main())
