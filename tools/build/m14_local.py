"""Build local desktop media with the normal M14 compiler and input checks."""
import argparse
from pathlib import Path

from m6 import ROOT, build


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', type=Path,
                        default=ROOT / 'distros/engacer-desktop-m14-stage14.json',
                        help='Committed desktop profile under distros/')
    args = parser.parse_args()
    print('Local development media only. No release qualification.', flush=True)
    build('local', args.profile, m14=True)


if __name__ == '__main__':
    main()
