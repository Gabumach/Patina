#!/usr/bin/env python3
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Lists the numbers of all texts by name, for classic/translations and menus.json.

Runs during the build. The headers are the ones that grit makes.
"""

import re
import sys

ids = {}
for path in sys.argv[2:]:
    with open(path, encoding='utf-8') as f:
        ids.update(re.findall(r'^#define (IDS_\w+) .*?(\d+)\)*$', f.read(), re.M))
with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as f:
    # Like grit's own headers, see ui/base/resource/allowlist.h: a release build
    # leaves out every text whose number isn't written like this somewhere. But a
    # file of an era can name any of them.
    f.writelines('{"%s", (::ui::AllowlistedResource<%s>(), %s)},\n' % (n, i, i)
                 for n, i in sorted(ids.items()))
