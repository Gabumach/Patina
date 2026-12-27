#!/usr/bin/env python3
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Lists the texts that say "Google Chrome" in Chrome, not just "Chrome".

Runs during the build. brand_texts.py <output> <Chrome's .grd and .grdp files>
"""

import re
import sys

names = set()
for path in sys.argv[2:]:
    with open(path, encoding='utf-8') as f:
        text = f.read()
    for name, message in re.findall(
            r'<message[^>]*?name="(\w+)"[^>]*>(.*?)</message>', text, re.S):
        if 'Google Chrome' in message:
            names.add(name)
with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as f:
    for name in sorted(names):
        f.write('#ifdef %s\n%s,\n#endif\n' % (name, name))
