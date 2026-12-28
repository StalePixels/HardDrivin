#!/usr/bin/env python3
"""Stops the build when bank view reaches its tables at 0xF7C0, or main memory its stack. usage: limits.py MAP"""
import re
import sys

LIMITS = {'BANK_17': 0xF7C0}
MAIN = 0xBE00                   # the stack grows down from 0xBFE0

text = open(sys.argv[1]).read()
for section, limit in LIMITS.items():
    end = int(re.search(r'^__%s_tail\s*= \$(\w+)' % section, text, re.M)[1], 16) & 0xFFFF
    if end > limit:
        sys.exit('%s ends at %04X, and its tables start at %04X' % (section, end, limit))
end = int(re.search(r'^__BSS_END_tail\s*= \$(\w+)', text, re.M)[1], 16)
if end > MAIN:
    sys.exit('main memory ends at %04X, after %04X' % (end, MAIN))
