#!/usr/bin/env python3
"""Compile planner tests and exercise the actual H5 diamond/stepper functions."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'h5.ino').read_text()

def function(signature):
    start = source.index(signature + ' {')
    opening = source.index('{', start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]

with tempfile.TemporaryDirectory(prefix='nanoels-diamond-tests-') as d:
    d = Path(d)
    compiler = os.environ.get('CXX', 'c++')
    def run(path, name):
        executable = d / name
        subprocess.run([compiler, '-std=c++11', '-O2', '-Wall', '-Wextra',
                        '-Werror', '-I', str(ROOT), str(path), '-o', str(executable)], check=True)
        subprocess.run([str(executable)], check=True)
    run(ROOT / 'tests/diamond_test.cpp', 'planner')
    signatures = [
        'bool stepTo(Axis* a, long newPos, bool continuous)',
        'bool stepToContinuous(Axis* a, long newPos)',
        'bool stepToFinal(Axis* a, long newPos)',
        'void moveAxis(Axis* a)',
        'void advanceThreadPassIfRequested(int operationStarts)',
        'long threadPassDepth(long start, long end, int operationStarts)',
        'bool threadPassAtEnd(Axis* main, Axis* aux, long mainEnd, long auxStart, long auxEnd, int direction)',
        'void feedThreadPass(Axis* main, Axis* aux, long mainTargetPos, long depthPos, long taperOrigin)',
        'int threadSpindleRpmCeiling()',
        'diamond::Limits diamondLimits()',
        'long diamondDistanceQuantumDu()',
        'int diamondSetupMaxRpm()',
        'long diamondMinimumEndDu()',
        'int diamondEndMaxRpm()',
        'bool diamondSetupError(const String& text)',
        'bool confirmDiamondRpm(long value)',
        'bool confirmDiamondEnds(long value)',
        'bool diamondCanStart()',
        'void rebaseDiamondOrigin()',
        'bool takeUpThreadBacklash(Axis* a, int direction)',
        'void modeDiamond()',
    ]
    functions = '\n\n'.join(function(s) for s in signatures)
    harness = (ROOT / 'tests/diamond_motion_test.cpp').read_text()
    path = d / 'motion.cpp'
    path.write_text(harness.replace('// FIRMWARE_FUNCTIONS', functions))
    run(path, 'motion')
