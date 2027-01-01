#!/usr/bin/env python3
"""Moves our changes to another Chromium version. See README.md.

  python classic/update.py check 162.0.8233.1   what would break? Changes nothing.
  python classic/update.py export               writes everything to ../../classic-patches
  python C:/src/classic-patches/update.py apply run it in the *new* version, in its src
                                                folder: puts everything back
  python classic/update.py deps                 puts our changes to Skia, V8 and other
                                                repositories back, for when gclient
                                                sync removed them
  python classic/update.py menus                writes MENUS.md again, after a change in
                                                menu_commands.cc
  python classic/update.py newdata              writes classic/new_data for new.py in
                                                installed browsers

Only committed work counts.
"""

import argparse
import collections
import html
import json
import os
import re
import shutil
import subprocess
import sys
import textwrap

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.dirname(HERE)
if not os.path.exists(os.path.join(SRC, 'chrome', 'VERSION')):
    SRC = os.getcwd()  # Started from classic-patches: use the current folder.
# Next to the "src" folder's parent, so that it survives a new checkout.
PATCHES = os.path.join(os.path.dirname(os.path.dirname(SRC)), 'classic-patches')


def git(*args, ok=(0,), binary=False, stdin=None):
    r = subprocess.run(['git', *args], cwd=SRC, input=stdin,
                       capture_output=True)
    if r.returncode not in ok:
        sys.exit('git %s failed:\n%s' % (args[0], r.stderr.decode('utf-8', 'replace')))
    return r.stdout if binary else r.stdout.decode('utf-8', 'replace')


def lines(*args, **kw):
    return [l for l in git(*args, **kw).split('\n') if l]


def find_base():
    """The Chromium version we're built on: the newest version tag below us."""
    tag = git('describe', '--tags', '--abbrev=0', '--match', '[0-9]*.*.*.*',
              'HEAD').strip()
    return tag


def our_files(base):
    """(files of Chromium that we changed, files that are only ours, removed)"""
    changed, new, removed = [], [], []
    for l in lines('diff', '--no-renames', '--name-status', base, 'HEAD'):
        kind, path = l.split('\t', 1)
        {'A': new, 'D': removed}.get(kind[0], changed).append(path)
    return changed, new, removed


def check(version):
    base = find_base()
    if subprocess.run(['git', 'rev-parse', '-q', '--verify', version + '^{commit}'],
                      cwd=SRC, capture_output=True).returncode:
        sys.exit("I don't have %s yet. Get it with:\n  git fetch origin tag %s"
                 % (version, version))
    changed, new, _ = our_files(base)
    # Merges in memory: neither the files nor the branch are touched.
    out = git('merge-tree', '--write-tree', '--merge-base=' + base, 'HEAD',
              version, ok=(0, 1))
    bad = collections.OrderedDict()
    for l in out.split('\n'):
        m = re.match(r'CONFLICT \((.*?)\):', l)
        if not m:
            continue
        for path in changed + new:
            if re.search(r'(^|\s)' + re.escape(path) + r'(\s|\.?$)', l):
                bad[path] = m.group(1)
    print('%s -> %s' % (base, version))
    print('  our own files:             %4d  (just copied)' % len(new))
    print('  changed files that merge:  %4d' % (len(changed) - len(bad)))
    print('  to fix by hand:            %4d' % len(bad))
    for path, why in bad.items():
        print('    %-15s %s' % ('GONE' if 'delete' in why else 'both changed', path))
    print('\nFiles that merge can still fail to build: a function we call may have '
          'changed.')


def export(out):
    if git('status', '--porcelain').strip():
        print('Note: you have changes that are not committed. They are left out.')
    base = find_base()
    changed, new, removed = our_files(base)
    marker = os.path.join(out, 'manifest.json')
    if os.path.isdir(out) and os.listdir(out) and not os.path.exists(marker):
        sys.exit('%s has other things in it. Pick another folder with --out.' % out)
    for d in ('patches', 'files', 'others'):
        shutil.rmtree(os.path.join(out, d), ignore_errors=True)

    # One patch per file of Chromium, so one that breaks doesn't stop the rest.
    for path in changed:
        dst = os.path.join(out, 'patches', path + '.patch')
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, 'wb') as f:
            f.write(git('diff', '--binary', '--full-index', base, 'HEAD', '--',
                        path, binary=True))
    # Our own files as they are.
    for path in new:
        dst = os.path.join(out, 'files', path)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        with open(dst, 'wb') as f:
            f.write(git('show', 'HEAD:' + path, binary=True))
    # What came from others, once more by itself.
    with open(os.path.join(HERE, 'origins.json'), encoding='utf-8') as f:
        origins = {k: v for k, v in json.load(f).items() if k != '_'}
    os.makedirs(os.path.join(out, 'others'), exist_ok=True)
    for name, info in origins.items():
        with open(os.path.join(out, 'others', name + '.patch'), 'wb') as f:
            f.write(git('diff', '--binary', '--full-index', info['commit'] + '^',
                        info['commit'], binary=True))
    with open(marker, 'w', encoding='utf-8') as f:
        json.dump({'base': base, 'commit': git('rev-parse', 'HEAD').strip(),
                   'changed': changed, 'new': new, 'removed': removed,
                   'others': origins}, f, indent=1)
    shutil.copyfile(os.path.abspath(__file__), os.path.join(out, 'update.py'))
    print('%d patches and %d own files -> %s' % (len(changed), len(new), out))


def apply(out):
    if git('status', '--porcelain').strip():
        sys.exit('Commit or stash your changes first.')
    with open(os.path.join(out, 'manifest.json'), encoding='utf-8') as f:
        manifest = json.load(f)
    exists = [p for p in manifest['new'] if os.path.exists(os.path.join(SRC, p))]
    if exists:
        sys.exit('This version already has our files, like %s.\nStart from a clean '
                 'one: git switch -c classic-162 162.0.8233.1' % exists[0])
    for path in manifest['new']:
        dst = os.path.join(SRC, path)
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(os.path.join(out, 'files', path), dst)
    good, conflicts, gone = [], [], []
    for path in manifest['changed']:
        if not os.path.exists(os.path.join(SRC, path)):
            gone.append(path)
            continue
        r = subprocess.run(['git', 'apply', '--3way', '--whitespace=nowarn',
                            os.path.join(out, 'patches', path + '.patch')],
                           cwd=SRC, capture_output=True)
        (conflicts if r.returncode else good).append(path)
    print('%d own files copied, %d patches fine.' % (len(manifest['new']), len(good)))
    if conflicts:
        print('\nFix by hand (look for <<<<<<<):')
        print('\n'.join('  ' + p for p in conflicts))
    if gone:
        print("\nNot in this version any more. Find where the code went, and read "
              'our patch:')
        print('\n'.join('  ' + os.path.join(out, 'patches', p + '.patch')
                        for p in gone))
    deps()


def deps():
    """Skia, V8 and a few others are git repositories of their own, so our commits
    don't hold what we changed there. Those changes are in classic/skia (GDI text)
    and classic/deps (Windows 7 and 8; where.txt says which folder)."""
    skia = os.path.join('third_party', 'skia')
    todo = [(os.path.join('skia', name), skia)
            for name in sorted(os.listdir(os.path.join(SRC, 'classic', 'skia')))]
    with open(os.path.join(SRC, 'classic', 'deps', 'where.txt'),
              encoding='utf-8') as f:
        for line in f:
            if line.strip():
                name, folder = line.split()
                todo.append((os.path.join('deps', name), folder))
    for name, folder in todo:
        # The Rust folder isn't a repository, and git would skip its files
        # without a word if it found Chromium's above it.
        env = dict(os.environ, GIT_CEILING_DIRECTORIES=os.path.dirname(
            os.path.join(SRC, folder)))
        def run(*args):
            return subprocess.run(['git', 'apply', '--whitespace=nowarn', *args,
                                   os.path.join(SRC, 'classic', name)],
                                  cwd=os.path.join(SRC, folder), env=env,
                                  capture_output=True)
        if run('--check', '-R').returncode == 0:
            print('%s: %s is already in.' % (folder, name))
        elif run().returncode == 0:
            print('%s: %s put back.' % (folder, name))
        else:
            print("%s: %s doesn't fit this version. Look for a newer one from its "
                  'author, see classic/origins.json.' % (folder, name))


def menus():
    """classic/MENUS.md: classic/menus_start.md and the names from the code."""
    folder = os.path.join(SRC, 'chrome', 'browser', 'ui', 'classic_era')
    texts = {}
    for name in ('chrome/app/generated_resources.grd', 'chrome/app/chromium_strings.grd',
                 'chrome/app/bookmarks_strings.grdp',
                 'chrome/app/media_router_strings.grdp',
                 'components/components_strings.grd'):
        path = os.path.join(SRC, *name.split('/'))
        if os.path.exists(path):
            with open(path, encoding='utf-8') as f:
                for m in re.finditer(r'<message name="(\w+)"[^>]*>(.*?)</message>',
                                     f.read(), re.S):
                    text = re.sub(r'<ex>.*?</ex>|<[^>]*>', '', m[2]).strip()
                    texts.setdefault(m[1], html.unescape(text).replace('&', '')
                                     .replace('Google Chrome for Testing', 'Chromium'))
    with open(os.path.join(folder, 'menu_commands.cc'), encoding='utf-8') as f:
        code = f.read()
    with open(os.path.join(HERE, 'menus_start.md'), encoding='utf-8') as f:
        out = [f.read().rstrip()]
    titles = {
        'Main': '`main` and `page_button`',
        'Tab': '`tab`: right-click a tab',
        'Page': '`page` and `text_field`: right-click a page',
        'AddressBar': '`address_bar`: right-click the address bar',
        'Bookmark': '`bookmark`: right-click a bookmark or the bookmarks bar',
    }
    for table, title in titles.items():
        body = re.search(r'constexpr MenuCommand k%sCommands\[\] = \{\n(.*?)\n\};'
                         % table, code, re.S)[1]
        rows = []
        for m in re.finditer(r'\{"(\w+)",(.*?)\},((?:\s*//[^\n]*)*)', body, re.S):
            words = ' '.join(l.strip().lstrip('/').strip()
                             for l in m[3].strip().split('\n')).strip()
            names = re.findall(r'IDS_\w+', m[2])
            says = texts.get(names[0], '') if names else ''
            rows.append((m[1], says, words))
        if table == 'Main':
            out += ['', '## ' + title, '', '| Name | Text | |', '|---|---|---|']
            out += ['| `%s` | %s | %s |' % row for row in rows]
        else:
            out += ['', '## ' + title, '']
            names = ', '.join('`%s`' % row[0] for row in rows)
            out += textwrap.wrap(names, 88, break_long_words=False)
            if any(row[2] for row in rows):
                out += ['']
                out += ['- `%s`: %s' % (row[0], row[2]) for row in rows if row[2]]
    path = os.path.join(HERE, 'MENUS.md')
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')
    print('Written: ' + path)


def newdata():
    """classic/new_data: what new.py needs, for installed browsers that have no
    source. Run after changing era_chrome*.cc, era_numbers.h, the pictures of a
    built-in era, or the pages in components/resources/classic."""
    sys.path.insert(0, HERE)
    import new
    data = os.path.join(HERE, 'new_data')
    shutil.rmtree(data, ignore_errors=True)
    for era in new.BUILT_IN:
        path = os.path.join(data, 'eras', era + '.json')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(new.era_json(era))
        for picture, file in new.pictures(era).items():
            dst = os.path.join(data, 'pictures', era, picture + '.png')
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copyfile(file, dst)
    pages = os.path.join(SRC, 'components', 'resources', 'classic')
    for era in new.BUILT_IN:
        for name in ('ssl-error', 'malware', 'net-error', 'player', 'controls'):
            src = os.path.join(pages, era, name)
            if os.path.isdir(src):
                shutil.copytree(src, os.path.join(data, 'pages', era, name))
    print('Written: ' + data)


def main():
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('what', choices=('check', 'export', 'apply', 'deps',
                                     'menus', 'newdata'))
    p.add_argument('version', nargs='?')
    p.add_argument('--out', default=HERE if os.path.exists(
        os.path.join(HERE, 'manifest.json')) else PATCHES)
    a = p.parse_args()
    if a.what == 'check':
        if not a.version:
            p.error('check needs a version, like 162.0.8233.1')
        check(a.version)
    elif a.what == 'export':
        export(os.path.abspath(a.out))
    elif a.what == 'menus':
        menus()
    elif a.what == 'newdata':
        newdata()
    elif a.what == 'deps':
        deps()
    else:
        apply(os.path.abspath(a.out))


if __name__ == '__main__':
    main()
