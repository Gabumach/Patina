#!/usr/bin/env python3
"""Starts a new era or a new inner page. See README.md.

  python classic/new.py era 47 --from 25        a new era that starts as a copy of 25
  python classic/new.py page history --era 47   your own chrome://history in that era
  python classic/new.py page ssl-error --era 47   a copy of its certificate error page;
                                                also: malware, net-error, player
                                                (for sound and video in pages) and
                                                controls (buttons, text fields...)
  python classic/new.py menus --era 47          a copy of its menus.json: what's in the
                                                menus. See MENUS.md

Neither needs a build. An era: start chrome.exe with --classic-era=47. After that, save
a file and Chrome shows the change right away, for pages too.
"""

import argparse
import json
import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.dirname(HERE)
ERAS = os.path.join(HERE, 'eras')
THEME = os.path.join(SRC, 'chrome', 'app', 'theme')
# Copied from the source tree for installed browsers, which have no source.
# python classic/update.py newdata writes it.
DATA = os.path.join(HERE, 'new_data')
BUILT_IN = ('5', '25', '47', '66')
ERROR_PAGES = ('ssl-error', 'malware', 'net-error')
PLAYER = 'player'
CONTROLS = 'controls'


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def check_name(name):
    if not re.fullmatch(r'[a-z0-9-]+', name):
        sys.exit('Use only small letters, digits and - in the name: ' + name)


def era_json(built_in):
    """era.json with everything a built-in era says, explained by the comments of
    era_numbers.h."""
    source = os.path.join(SRC, 'ui', 'classic', 'era_chrome%s.cc' % built_in)
    header_path = os.path.join(SRC, 'ui', 'classic', 'era_numbers.h')
    if not (os.path.exists(source) and os.path.exists(header_path)):
        path = os.path.join(DATA, 'eras', built_in + '.json')
        if os.path.exists(path):
            return read(path)
        sys.exit('Missing %s. Run python classic/update.py newdata in the source '
                 'folder.' % path)
    values = {}
    for name, value in re.findall(r'\.(\w+) =\s*([^;]*?),(?=\s*(?://|\.|\n|\}))',
                                  read(source)):
        rgb = re.fullmatch(r'Rgb\((\d+),\s*(\d+),\s*(\d+)\)', value)
        if rgb:
            value = '"#%02X%02X%02X"' % tuple(map(int, rgb.groups()))
        elif value.endswith('f'):
            value = value[:-1]
        values[name] = value

    out = ['// The numbers of this era. Change one and save: Chrome shows it right away.',
           '// Remove a line, and it comes from the era in "based_on".',
           '{', '  "based_on": %s,' % json.dumps(built_in)]
    header = read(header_path)
    body = header[header.index('struct EraNumbers {'):header.rindex('};')]
    for line in body.split('\n')[1:]:
        member = re.fullmatch(r'  (?:int|bool|uint32_t|float) (\w+);', line)
        if member:
            out.append('  "%s": %s,' % (member[1], values.pop(member[1])))
        elif line.startswith('  //') or not line:
            out.append(line)
    if values:
        sys.exit('Not in era_numbers.h: ' + ', '.join(values))
    while not out[-1]:
        out.pop()
    return '\n'.join(out + ['}', ''])


def pictures(built_in):
    """{'tab_close': file} for every picture of a built-in era."""
    grd = os.path.join(THEME, 'theme_resources.grd')
    swaps_path = os.path.join(SRC, 'chrome', 'browser', 'ui', 'classic_era',
                              'era_pictures.cc')
    if not (os.path.exists(grd) and os.path.exists(swaps_path)):
        return {}
    files = dict(re.findall(r'<structure [^>]*name="IDR_(\w+)"\s+file="(classic/[^"]+)"',
                            read(grd)))
    found = {n: f for n, f in files.items() if f.startswith('classic/5/')}
    if built_in != '5':
        mine = 'classic/%s/' % built_in
        swaps = dict(re.findall(r'ReplacePicture\(\s*IDR_(\w+),\s*IDR_(\w+)\)',
                                read(swaps_path)))
        swaps = {n: s for n, s in swaps.items() if files.get(s, '').startswith(mine)}
        found.update({n: files[s] for n, s in swaps.items()})
        # The ones only this era has are used by their own name.
        found.update({n: f for n, f in files.items()
                      if f.startswith(mine) and n not in swaps.values()})
    return {n.lower(): os.path.join(THEME, 'default_100_percent', *f.split('/'))
            for n, f in found.items()}


def new_era(name, start):
    check_name(name)
    folder = os.path.join(ERAS, name)
    if name in BUILT_IN or os.path.exists(folder):
        sys.exit('There already is an era ' + name)
    source = os.path.join(ERAS, start)
    if start in BUILT_IN:
        write(os.path.join(folder, 'era.json'), era_json(start))
        os.makedirs(os.path.join(folder, 'pictures'))
        found = pictures(start)
        if found:
            for picture, file in found.items():
                shutil.copyfile(file, os.path.join(folder, 'pictures',
                                                   picture + '.png'))
        else:
            data_pictures = os.path.join(DATA, 'pictures', start)
            if os.path.isdir(data_pictures):
                for file in os.listdir(data_pictures):
                    if file.endswith('.png'):
                        shutil.copyfile(os.path.join(data_pictures, file),
                                        os.path.join(folder, 'pictures', file))
        # Changes that were made to the built-in era with files.
        if os.path.isdir(os.path.join(source, 'pictures')):
            shutil.copytree(os.path.join(source, 'pictures'),
                            os.path.join(folder, 'pictures'), dirs_exist_ok=True)
        if os.path.exists(os.path.join(source, 'era.json')):
            print('Note: eras/%s/era.json also counts for the new era, but only for the '
                  'lines you remove from its era.json.' % start)
    elif os.path.exists(os.path.join(source, 'era.json')):
        # Its pages aren't copied: an era uses those of the one it's based on.
        shutil.copytree(source, folder, ignore=shutil.ignore_patterns('pages'))
        path = os.path.join(folder, 'era.json')
        write(path, re.sub(r'"based_on":\s*[^,\n]+', '"based_on": ' + json.dumps(start),
                           read(path), count=1))
    else:
        sys.exit('There is no era ' + start)
    print('Made ' + folder)
    print('  era.json   sizes, yes/no choices, colors')
    print('  pictures   replace the ones you want. Those you keep as they are can go.')
    print('Look at it with: chrome.exe --classic-era=' + name)


def built_in_below(era):
    """The built-in era that this one is based on in the end."""
    seen = set()
    while era not in BUILT_IN and era not in seen:
        seen.add(era)
        path = os.path.join(ERAS, era, 'era.json')
        based_on = re.search(r'^\s*"based_on":\s*"?([\w-]+)',
                             read(path) if os.path.exists(path) else '', re.M)
        era = based_on[1] if based_on else '5'
    return era if era in BUILT_IN else '5'


def new_page(name, era):
    check_name(name)
    if era not in BUILT_IN and not os.path.exists(os.path.join(ERAS, era, 'era.json')):
        sys.exit('There is no era %s. Make it first: python classic/new.py era %s' % (era, era))
    folder = os.path.join(ERAS, era, 'pages', name)
    if os.path.exists(folder):
        sys.exit('It already exists: ' + folder)
    if name in ERROR_PAGES + (PLAYER, CONTROLS):
        template = None
        for built_in in (built_in_below(era), '25', '5'):
            for base in (os.path.join(SRC, 'components', 'resources', 'classic'),
                         os.path.join(DATA, 'pages')):
                path = os.path.join(base, built_in, name)
                if os.path.isdir(path):
                    template = path
                    break
            if template:
                break
        if not template:
            sys.exit('Missing the built-in %s page. Run python classic/update.py '
                     'newdata in the source folder.' % name)
        shutil.copytree(template, folder)
        print('Made ' + folder)
        if name == PLAYER:
            print('Look at it: any page with <video controls> or <audio controls>.')
            return
        if name == CONTROLS:
            print('Look at it: any page with buttons, text fields, lists and so on.')
            return
        print('Look at it: chrome://interstitials has every warning (turn it on '
              'once in chrome://chrome-urls), and '
              'chrome://network-error/-105 a network error.')
        return
    shutil.copytree(os.path.join(HERE, 'template_page'), folder)
    print('Made ' + folder)
    print('Start Chrome%s and open chrome://%s'
          % ('' if era == '5' else ' with --classic-era=' + era, name))


def new_menus(era):
    path = os.path.join(ERAS, era, 'menus.json')
    if not os.path.exists(os.path.join(ERAS, era, 'era.json')):
        sys.exit('There is no era %s. Make it first: python classic/new.py era %s' % (era, era))
    if os.path.exists(path):
        sys.exit('It already exists: ' + path)
    # The nearest one that it's based on.
    start = era
    while not os.path.exists(os.path.join(ERAS, start, 'menus.json')):
        based_on = re.search(r'^\s*"based_on":\s*"?([\w-]+)',
                             read(os.path.join(ERAS, start, 'era.json')), re.M)
        start = based_on[1] if based_on else '5'
    shutil.copyfile(os.path.join(ERAS, start, 'menus.json'), path)
    print('Made %s, a copy of the one of %s' % (path, start))
    print('All names are in classic/MENUS.md. Take out the menus you want to keep as '
          'they are.')


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    what = parser.add_subparsers(dest='what', required=True)
    era = what.add_parser('era')
    era.add_argument('name')
    era.add_argument('--from', dest='start', default='25', help='the era to copy (25)')
    page = what.add_parser('page')
    page.add_argument('name', help='history for chrome://history')
    page.add_argument('--era', default='5', help='5 means every era without its own')
    menus = what.add_parser('menus')
    menus.add_argument('--era', required=True)
    args = parser.parse_args()
    if args.what == 'era':
        new_era(args.name, args.start)
    elif args.what == 'menus':
        new_menus(args.era)
    else:
        new_page(args.name, args.era)


if __name__ == '__main__':
    main()
