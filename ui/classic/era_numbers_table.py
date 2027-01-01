#!/usr/bin/env python3
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Lists what's in era_numbers.h, so that era.json can set it by name.

Runs during the build. A new number in era_numbers.h needs nothing else.
"""

import re
import sys

KINDS = {'int': 'NUMBER', 'bool': 'YES_NO', 'uint32_t': 'COLOR',
         'float': 'FLOAT'}

with open(sys.argv[1], encoding='utf-8') as f:
    found = re.findall(r'^  (int|bool|uint32_t|float) (\w+);', f.read(), re.M)
with open(sys.argv[2], 'w', encoding='utf-8', newline='\n') as f:
    f.writelines('CLASSIC_%s(%s)\n' % (KINDS[kind], name) for kind, name in found)
