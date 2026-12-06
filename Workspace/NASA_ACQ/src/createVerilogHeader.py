#!/usr/bin/env python3

import io
import re
from pathlib import Path

# "#define CFG_EVR_ACQ_STOP_CODE  96"
# "#define GPIO_IDX_FIRMWARE_DATE              0 // Firmware build POSIX date (R)"
_def = re.compile(r'''
^\s* \# \s* define \s+ ( (?:GPIO_IDX|CFG_)\S+ ) \s+ ( \S+ ) (\s.*)? \s* $
''', re.VERBOSE)

def getargs():
    from argparse import ArgumentParser
    P = ArgumentParser()
    P.add_argument('header', metavar='FILE', type=Path, nargs='+',
                   help='Header(s) containing definitions to translate')
    P.add_argument('-o', '--output', metavar='FILE', type=Path,
                   help='Output .v file')
    return P

def main(args):
    O = io.StringIO()
    O.write('// Machine-generated -- do not edit\n')
    for f in args.header:
        f: Path
        for line in f.read_text().splitlines():
            line = line.strip()
            M = _def.match(line)
            if M is None:
                continue

            name,value,cmt = M.groups()
            cmt = (cmt or '').strip()

            O.write(f'parameter {name} = {value}, {cmt}\n')

    O.seek(0)
    out = O.getvalue()
    if args.output:
        args.output.write_text(out)
    else:
        print(out)

if __name__=='__main__':
    main(getargs().parse_args())
