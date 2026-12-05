"""Publish a qualified M14 stage; resume matching drafts, never replace public media.

Default is validation only. --publish executes the owner's authorized delivery.
Website Save/readback and close_stage remain separate gates before the next build.
"""
import argparse,hashlib,json,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];REPO='enginsoysal/engacer-os'

def require_release_check(condition, message):
    if not condition:
        raise AssertionError(message)


def read(path):return json.loads(path.read_text(encoding='utf-8'))
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def run(*args):return subprocess.check_output(list(args),cwd=ROOT).decode('utf-8')

def api_json(path,missing=False,paginate=False):
    args=['gh','api',path]+(['--paginate','--slurp'] if paginate else [])
    result=subprocess.run(args,cwd=ROOT,capture_output=True)
    if result.returncode:
        if missing and b'HTTP 404' in result.stderr:return None
        raise RuntimeError('Release API read failed; no release is created or replaced: '+result.stderr.decode('utf-8',errors='replace'))
    return json.loads(result.stdout)

def lookup_release(tag,request=api_json):
    """Authenticated tag lookup can hide drafts; resolve their exact listed ID.

    Only a successful complete listing can establish absence. Permission/network
    failures never authorize creation, and a public release remains immutable.
    """
    base=f'repos/{REPO}/releases'
    release=request(base+'/tags/'+tag,missing=True)
    if release is None:
        pages=request(base+'?per_page=100',paginate=True)
        matches=[row for page in pages for row in page if row['tag_name']==tag]
        if not (len(matches)<=1):
            raise AssertionError('Duplicate matching release records')
        if not matches:return None
        release=request(base+'/'+str(matches[0]['id']))
        if not (release['id']==matches[0]['id']):
            raise AssertionError('Listed release identity changed')
    if not (release['tag_name']==tag):
        raise AssertionError('Release tag changed')
    return release

def check_release(release,expected,reference,body,draft):
    if not (release['draft']==draft and not release['prerelease']):
        raise AssertionError('Unexpected release visibility')
    if not (release['target_commitish']==reference):
        raise AssertionError('Release targets different source')
    if not (release['body'].replace('\r\n','\n')==body.replace('\r\n','\n')):
        raise AssertionError('Release notes differ')
    records={a['name']:a for a in expected}
    require_release_check(len(records)==20, 'Expected 20 distinct release assets')
    names=set()
    for asset in release['assets']:
        name=asset['name']
        require_release_check(name not in names and name in records, 'Unexpected or duplicate asset')
        names.add(name)
        row=records[name]
        require_release_check(asset['size']==row['size'] and asset['digest']=='sha256:'+row['sha256'], name)
    if not draft:require_release_check((len(names)==20), 'Incomplete public release')
    return [row['name'] for row in expected if row['name'] not in names]

def preceding_delivery_allows_publication(number, proof):
    if proof.get('stage') != f'M14.{number - 1}':
        return False
    if proof.get('passed') is True:
        return True
    # The owner assigned the M14.10 homepage issue to the BrixCanvas chat.
    return (
        number == 11
        and proof.get('status') == 'native_released_homepage_save_failed'
        and proof.get('native_source_media_passed') is True
        and proof.get('github_assets_verified') == 25
        and proof.get('public_downloads_passed') is True
        and proof.get('public_milestone_passed') is True
        and proof.get('homepage_save_passed') is False
    )


def verify_accepted_media(number, accepted, manifest, assets):
    qualification = f'M14-STAGE{number}-VM-v1'
    image = f'EngacerOS-M14STAGE{number}'
    iso = image + '.iso'
    vmware = image + '-VMware.zip'
    hashes = {asset['name']: asset['sha256'] for asset in assets['assets']}
    require_release_check(
        accepted.get('qualification') == manifest.get('qualification_scope') == qualification
        and accepted.get('build_id') == manifest.get('build_id'),
        'Acceptance and the release build manifest identify different builds')
    require_release_check(
        bool(accepted.get('iso_sha256'))
        and accepted['iso_sha256'] == manifest['artifacts'][iso]['sha256'] == hashes.get(iso),
        'The release ISO differs from the accepted ISO')
    require_release_check(
        bool(accepted.get('vmware_zip_sha256'))
        and accepted['vmware_zip_sha256'] == hashes.get(vmware),
        'The release VMware ZIP differs from the accepted ZIP')

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--stage',type=int,required=True);p.add_argument('--publish',action='store_true');stage=p.parse_args();number=stage.stage;require_release_check((1<=number<=15), 'Validation failed at publish14.py:70')
    work=ROOT/f'build/m14-native/stage{number}';evidence=ROOT/f'evidence/M14/{number}';tag=f'm14{number}-v0.14.{number}'
    if not (not (evidence/'publication-results.json').exists()):
        raise AssertionError('This stage is already closed and immutable')
    previous=ROOT/f'evidence/M14/{number-1}/publication-results.json'
    if not (preceding_delivery_allows_publication(number, read(previous))):
        raise AssertionError('Verify the preceding stage delivery first')
    acceptance = evidence / 'acceptance-results.json'
    require_release_check(acceptance.is_file(), f'M14.{number} exact-stage acceptance is missing: {acceptance.relative_to(ROOT)}')
    accepted=read(acceptance);visual=read(evidence/'visual-review.json');assets=read(work/'release-assets.json');notes=read(work/'release-notes.json');body=(work/'release-notes.md').read_text(encoding='utf-8')
    if not (accepted['passed'] and visual['passed'] and accepted['stage']==f'M14.{number}'):
        raise AssertionError('Validation failed at publish14.py:76')
    if not (accepted['build_id']==visual['build_id']==assets['build_id'] and assets['qualification']==f'M14-STAGE{number}-VM-v1'):
        raise AssertionError('Validation failed at publish14.py:77')
    if not (len(assets['assets'])==len({a['name'] for a in assets['assets']})==20):
        raise AssertionError('Validation failed at publish14.py:78')
    if not (notes['encoding']=='UTF-8' and sha(work/'release-notes.md')==notes['sha256']):
        raise AssertionError('Validation failed at publish14.py:79')
    reference=run('git','rev-parse','HEAD').strip();require_release_check((reference==notes['source_commit']), 'Validation failed at publish14.py:80')
    if not (not run('git','status','--porcelain','--untracked-files=no').strip()):
        raise AssertionError('Commit source, evidence and manuals first')
    if not (json.loads(run('gh','repo','view','--json','nameWithOwner'))['nameWithOwner']==REPO):
        raise AssertionError('Validation failed at publish14.py:82')
    sys.path.insert(0,str(ROOT/'tests/m12'));from verify_components import git_inputs
    manifest = read(ROOT / f'dist/m14stage{number}-build-manifest.json')
    if number >= 13:
        verify_accepted_media(number, accepted, manifest, assets)
    git_inputs(manifest['source_sha256'])
    for row in assets['assets']:
        path=ROOT/'dist'/row['name'];require_release_check((path.name==row['name'] and path.is_file() and path.stat().st_size==row['size'] and sha(path)==row['sha256']), 'Validation failed at publish14.py:86')
    if not stage.publish:print('PASS: committed qualified source, UTF-8 notes and twenty assets; no external change.');return
    release=lookup_release(tag)
    if release is None:
        run('gh','release','create',tag,'--draft','--target',reference,'--title',body.splitlines()[0].removeprefix('# '),'--notes-file',str(work/'release-notes.md'))
        release=lookup_release(tag)
        if not (release is not None):
            raise AssertionError('Created draft is not readable; stop before uploads')
    endpoint=f'repos/{REPO}/releases/'+str(release['id'])
    missing=check_release(release,assets['assets'],reference,body,True)
    if missing:run('gh','release','upload',tag,*[str(ROOT/'dist'/name) for name in missing])
    release=json.loads(run('gh','api',endpoint));require_release_check((not check_release(release,assets['assets'],reference,body,True)), 'Incomplete draft')
    run('gh','release','edit',tag,'--draft=false','--latest')
    release=json.loads(run('gh','api',endpoint));check_release(release,assets['assets'],reference,body,False)
    target=json.loads(run('gh','api',f'repos/{REPO}/git/ref/tags/{tag}'));require_release_check((target['object']['type']=='commit' and target['object']['sha']==reference), 'Validation failed at publish14.py:99')
    (evidence/'github-tag.json').write_bytes((json.dumps(target,indent=2)+'\n').encode())
    print('Published '+release['html_url']+' with twenty matching immutable assets. Run independent download and complete website verification next.')

if __name__=='__main__':main()
