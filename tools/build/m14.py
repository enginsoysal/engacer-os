"""Build isolated M14 native stages after the preceding public delivery."""
import argparse
import json
from pathlib import Path
from m6 import build

ROOT = Path(__file__).resolve().parents[2]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--stage', type=int, required=True, choices=range(1, 16))
    parser.add_argument('--development', action='store_true',
                        help='Build development media after verified native delivery')
    parser.add_argument('--profile', type=Path, help='Use a distribution profile from distros/')
    args = parser.parse_args()
    if args.stage == 10:
        # M14.9 delivered a reference laboratory and had no release ISO.
        progress = ROOT / 'docs/milestones/m14-progress.json'
        stages = json.loads(progress.read_text(encoding='utf-8'))['stages']
        lab = next(stage for stage in stages if stage['id'] == 'M14.9')
        assert lab['status'] == 'complete', 'Close the M14.9 reference laboratory first'
    else:
        previous = ROOT / f'evidence/M14/{args.stage-1}/publication-results.json'
        proof = json.loads(previous.read_text(encoding='utf-8'))
        assert proof.get('stage') == f'M14.{args.stage-1}', 'Invalid preceding delivery record'
        if args.development:
            assert proof['passed'] or proof.get('native_source_media_passed') is True, (
                'Verify the preceding native delivery before building development media')
        else:
            assert proof['passed'], 'Close the preceding public delivery first'
    assert not (ROOT / f'evidence/M14/{args.stage}/publication-results.json').exists(), 'Accepted media are immutable'
    profile_name = f'engacer-desktop-m14-stage{args.stage}.json' if args.stage in (12, 13) else 'engacer-desktop-m14.json'
    profile = args.profile or ROOT / 'distros' / profile_name
    assert json.loads(profile.read_text(encoding='utf-8'))['version'] == f'0.14.{args.stage}'
    build('stage'+str(args.stage), profile, m14=True)

if __name__ == '__main__':
    main()
