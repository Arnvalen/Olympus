"""Install fan adventures: python -I install_adventures.py <Adventures dir> <zip>...

Each .pak of a zip goes to <Adventures>/<name>/ with the files that share its
name. Only game file types are taken, an adventure already there is kept.
"""
import os
import re
import sys
import zipfile

KINDS = {'.pak', '.txt', '.set', '.map', '.mp3'}


def base(name):
    return name.replace('\\', '/').rsplit('/', 1)[-1]


def fix_names(info):
    # Old zips: names in Windows-1252 read as cp437, or "\\" in one place only.
    if not info.flag_bits & 0x800 and re.search('[\u0370-\u03ff]', info.filename):
        info.filename = info.filename.encode('cp437').decode('cp1252')
    info.orig_filename = info.orig_filename.replace('\\', '/')


def main(target, zips):
    for z in zips:
        with zipfile.ZipFile(z) as archive:
            files = [i for i in archive.infolist() if not i.is_dir()]
            for i in files:
                fix_names(i)
            for pak in [i for i in files if i.filename.lower().endswith('.pak')]:
                name = base(pak.filename)[:-4]
                if not name.strip(' .') or re.search(r'[<>:"|?*\x00-\x1f]', name):
                    print('SKIP bad name', z)
                    continue
                folder = os.path.join(target, name)
                if os.path.exists(folder) or os.path.exists(folder + '.pak'):
                    print('KEPT', name)
                    continue
                data = {}
                for i in files:
                    n = base(i.filename)
                    if n.startswith(name) and os.path.splitext(n)[1].lower() in KINDS:
                        data[n] = archive.read(i)
                os.mkdir(folder)
                for n, content in data.items():
                    with open(os.path.join(folder, n), 'wb') as f:
                        f.write(content)
                print('OK', name, len(data), 'files')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf8')
    main(sys.argv[1], sys.argv[2:])
