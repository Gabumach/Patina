#!/usr/bin/env python3
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Lists the numbers of all texts by name, for classic/translations.

Runs during the build. The headers are the ones that grit makes.
"""

import re
import sys

ids = {}
for path in sys.argv[2:]:
    with open(path, encoding='utf-8') as f:
        ids.update(re.findall(r'^#define (IDS_\w+) .*?(\d+)\)*$', f.read(), re.M))
with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as f:
    f.writelines('{"%s", %s},\n' % item for item in sorted(ids.items()))
