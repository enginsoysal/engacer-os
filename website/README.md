# Engacer OS website

[X09 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x09-first-sequence-preview) · [MSI property scheduling and file selection](../docs/roadmap/x09.md). The original CMake MSI advances past type 307 and stops at the directory table. CMake installation remains open.

[X08 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x08-migration-preview) · [Offline VM migration and recovery](../docs/roadmap/x08.md). Keep backups. Stage a copy of a version 1 volume with a fresh X08 installation, then boot the separate output alone.

[X07 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x07-volume-preview) · [Storage and interrupted writes](../docs/roadmap/x07.md). Fresh disposable disks only. The new catalog has 1,536 slots shared by files and directories. Existing volumes require future migration work.

[X06 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x06-https-preview) · [Windows x64 live HTTPS](../docs/roadmap/x06.md). Google pprof fetched two changing profiles over TLS with an explicit application CA and rejected three certificate errors in QEMU.

[X05 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x05-dns-preview) · [Windows x64 DNS and connection errors](../docs/roadmap/x05.md). QEMU verified hostname resolution, an unknown name, refusal, cancellation and timeout on an isolated network.

[X04 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x04-native-tcp-preview) · [Outbound Windows x64 TCP](../docs/roadmap/x04.md). A stock client fetched changing data from a separate server and rejected a malformed response. One outbound Windows stream at a time.

[X03 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x03-task-resources-preview) · [Windows x64 resource measurements](../docs/roadmap/x03.md). QEMU recorded 64 above-range address requests while the Collector started. The next 4 MiB reservation succeeded within the supported window.

[X02 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x02-generic-msi-preview) · [Double-click an MSI in Files](../docs/roadmap/x02.md). No MSI is bundled. The QEMU test installs the separately supplied OpenTelemetry Collector x64 MSI and checks the service after a cold boot.

[X01 preview](https://github.com/enginsoysal/engacer-os/releases/tag/x01-x64-preview) · [Three x64 command-line tasks and limitations](../docs/roadmap/x01.md). X01 reproduces the B06 ISO. Only 7-Zip was installed through Windows Apps. The test staged SQLite and gofmt separately.

[B06 desktop preview](https://github.com/enginsoysal/engacer-os/releases/tag/b06-desktop-preview) · [Build checks and evidence](../docs/roadmap/b06.md) · [Regular desktop 2612.16.2](https://github.com/enginsoysal/engacer-os/releases/tag/2612.16.2)

## Previous publication history

**Historical native release [M14.10 / 0.14.10](https://github.com/enginsoysal/engacer-os/releases/tag/m1410-v0.14.10).** Native app bundles have private DLLs, registry and temporary storage, with generation-checked ownership and tested i386 helpers. The two-app test verifies a migrated bundle after its neighbor is updated, repaired and removed. The same ISO was installed and cold-started in QEMU and VMware.


M14.8 native/source/media qualification passes: 105 native and 41 supporting host groups across 147 campaign tasks, including actual VMware installation and two independent starts. Original SumatraPDF 3.6.1 x64 EXE GUI installation, cold removal and cold reinstall pass. Both installation cycles verify four original payloads and two actual shortcuts. The PDF reader itself remains unqualified. Previous 7-Zip and Notepad++ MSI scopes are retained.

All twenty GitHub release assets were independently downloaded and verified, including ZIP CRC and the embedded ISO. Native homepage Save remains blocked by the reproduced BrixCanvas website-read error; articles synchronize from GitHub. Complete public content checks are recorded separately; a stale homepage is not counted as successful publication. [Status](../docs/roadmap/status.md), [acceptance](../evidence/M14/8/acceptance-results.json), [release](../docs/releases/m148-v0.14.8.md).

Historical M14.6 publication: twenty verified downloads, 594 pages, 385 exact-source articles and 4383 links; [immutable receipt](../evidence/M14/6/publication-results.json).

## Historical M14.5 delivery

The immutable historical delivery passes 60 native and 13 host groups, twenty verified assets and a public audit of 588 pages/379 exact-source articles/4307 links. [Historical publication receipt](../evidence/M14/5/publication-results.json).

## Historical M14.4 delivery

M14.4 complete native/public delivery is retained under its recorded owner scope. [Receipt](../evidence/M14/4/publication-results.json).

## Historical M14.3 public delivery

Historical native delivery was M14.3: selected Unicode files/paths/search, sharing/locks, persistent user settings and copied environments over the retained native runtime. All 29 native groups and five supporting host groups pass. Complete actual website verification passes: 555 pages, 359 exact-source articles and 4,063 links, with zero known broken targets and 12 explicitly unverified external references. Homepage/recovery native Saves and public desktop/mobile/search/manual/download checks pass. [Publication receipt](../evidence/M14/3/publication-results.json). [Native acceptance](../evidence/M14/3/acceptance-results.json), [stage gates](../docs/milestones/m14-3.md). Firefox remains download-only and general Windows GUI execution remains unavailable. M14.15 is the mandatory whole-system optimization gate.

## Historical M14.2 public delivery

Historical native delivery is M14.2: qualified bounded Windows processes, threads, TLS, shared synchronization and the selected C exception/unwind profile. Firefox remains download-only and general Windows GUI execution is unavailable. Complete actual website verification passes: 545 pages, 352 exact-source articles and 3,932 links, with zero known broken targets and 12 explicitly unverified external references. Native homepage/recovery Save and desktop/mobile search/navigation/manual/download checks pass. [M14.2 receipt](../evidence/M14/2/publication-results.json). Earlier M14.1 loader and M14.0 research records remain historical; M14.15 is the mandatory whole-system optimization gate.

## Historical portal records

The later owner-revised M13.13 scope accepted ninety minutes; the original eight-hour/two-hour gates were interrupted and did not pass. Earlier requirements and receipts below remain historical. [M13.13 record](../docs/handbook/stability-m1313.md).

**Historical freeze requirement â€” testing only:** frequent freezes are reported on M13.8, following M13.7. Historical scoped task passes do not qualify stability. M13.9-M13.12 finish the product in order; all stability investigation and the blocking eight-real-hour gate occur in M13.13.

## Historical portal â€” 18 November 2026

M13.12 final integration and twenty independently verified GitHub assets pass: 162 native and 47 VMware checks, fourteen controller profiles, 106 original MSI payloads and 95 app frames. The current installation and first-day guides lead their tasks. Actual native homepage/recovery Saves, desktop/mobile/search/source/download checks and complete fresh public verification pass: 508 pages, 327 exact-source articles, 3,606 links, zero known broken targets and 13 explicitly unverified external HEAD references. [M13.12 receipt](../evidence/M13/12/publication-results.json). M13.13 follows. Stability remains exclusively M13.13.

Historical delivery: M13.9 native and public delivery is complete within its scoped motion/cursor qualification: twenty matching assets, actual homepage/recovery Saves, desktop/mobile search/task navigation, 488 pages, 313 exact-source articles and 3,441 links. Zero known broken targets; 13 external HEAD references remain unverified. [Historical M13.9 receipt](../evidence/M13/9/publication-results.json). The following M13.8 publication receipt remains historical: its twenty matching assets and independent ISO/VMware downloads pass. Native homepage/recovery Saves and fresh public desktop/mobile/search/source/link verification pass: 477 pages, 306 exact-source articles and 3,364 links. The audit retains 13 unverified external HEAD references, with zero known broken targets. [Receipt](../evidence/M13/8/publication-results.json). Current install and Settings guides lead their reader tasks; retained Files/Start/desktop guides keep their versioned scope. Per-document provenance and pinned image/source blobs remain authoritative.

## Historical M13.0 portal baseline â€” 17 November 2026

M13.0 is design-only OS work; M12.18 remains the qualified native download.
The task-first portal is driven by `website/brix/portal.json`, validated by
`portal.test.mjs` and published as a short current index, five ordered task-route
pages and a separate complete naturally ordered archive. Existing article URLs
remain stable. `design.mjs` now generates the M13.0 native homepage composition;
the older `nativeDesign` export stays available for historical M12 tests.

The [portal/search contract](../docs/architecture/website-m13.md) separates actual
content organization from renderer capabilities. The same-page accessible search
is an [interactive design prototype](design-m13/search-prototype.html), not a
production claim. The native Search Brix inspected in the editor exposes a query
and submit form; production still uses `/search`. Article-sidebars, curated
renderer pagination and the production overlay remain explicitly tracked work.
Do not deploy unrelated shared BrixCanvas changes or move production hosting.
After every M13 stage, wait for content sync, refresh/save the native homepage,
and verify current guides, archives, download hashes, source, mobile and search.

Earlier sections below describe historical publication approaches and evidence.

The Engacer OS website belongs inside BrixCanvas at **https://engaceros.brixcanvas.com**. M12.18 is the frozen final M12 native stage; all M12.0â€“M12.18 stages are complete within their declared scopes. Its immutable release includes the matching ISO and VMware package. The final public receipt records 406 checked pages, 2,853 HTTP links and twenty release assets. Earlier milestone sections below are historical records. The internal site ID/slug and scoped publisher key remain unchanged; historical release identities stay intact. OS sources remain in this independent repository; website content uses ordinary editable BrixCanvas Brix and articles.

## Historical M12 publication

Follow [M12.0â€“M12.18](../docs/milestones/m12.md) strictly in order. The homepage
distinguishes original design concepts from actual native captures and tested
downloads. M12.0 has no new ISO. Its linked concept gallery and design prerelease
cannot qualify runtime behavior. The reader index places the tested installation
first, then current M12 work, established M11 guides, daily use, architecture,
roadmap, website maintenance and the archive. Every article remains discoverable.

Native M12 releases are selected numerically and only after their public ISO,
VMware ZIP and build manifest exist. Design prereleases cannot become an OS
download. M12.18's homepage uses its actual native 4K capture and matching guide;
its qualification and complete public receipt are recorded in evidence/M12/18. Refresh the editor after article sync
before changing its four native sections, then explicitly Save and verify the
public desktop/mobile layout, links, source provenance and downloadable hashes.

During M12.0 publication, real server responses included 502, 429 and a request
timeout. The publisher now spaces requests by at least 2.1 seconds and allows at
most three retries for repeatable GET/exact-body PATCH operations. It respects
Retry-After up to 180 seconds and stops rather than retrying earlier when a
longer delay is requested. Transient gateway errors/timeouts use bounded backoff.
POST creation is never blindly repeated; the existing exact empty-draft recovery
rules remain authoritative. Authentication, validation and ownership failures
stop immediately. Retry-policy and ownership tests run before publication; final
article inventory/readback remains mandatory. The publication job allows thirty minutes
for the paced full inventory plus its bounded retries. This adds resilience without
claiming the external service cannot fail. Keep failed/cancelled runs in the
publication record and reload the native editor after the final successful sync.

## Native website

### Historical M10 publication â€” 10 November 2026

The Engacer OS M10 homepage uses the four editable native sections from
`website/brix/design.mjs`, the canonical engaceros.brixcanvas.com route and the
renamed enginsoysal/engacer-os repository. Current setup, Devices/USB tasks and
later hardware limits are linked directly. English Markdown articles and official
GitHub downloads are synchronized automatically, with per-article source commits.
The public check is `python tests/m10/website.py`; publication proof belongs under
`evidence/documentation/homepage-m10`, separate from runtime qualification.

### Historical M9.2 homepage follow-up

The historical M9.2 native homepage was **published and verified**, retaining the
preferred layout. The historical composition recorded the matching English copy:
current VMware setup, supported controller scope, display/resource evidence,
explicit hardware/application limits and correct installation/restart guidance.
Fresh public readback contains M9.2 and no M7.3 homepage reference. The M9.2
manual and official ISO/VMware ZIP links and complete hashes were checked.
All 145 native articles remain present (143 source articles plus the two
generated index/download articles). Desktop and narrow mobile layouts were
reviewed; measured document width equals viewport width without horizontal
overflow, and the mobile menu exposes the main navigation.

The previous Save failure is resolved. The editor sends the native blog data
with its canvas, exceeding the framework's default 1 MiB action-body cap. The
owner-approved bounded BrixCanvas correction retains the live application and
raises only that cap to 4 MiB. A fresh native Save sent 1,278,039 characters
with all 145 posts, received HTTP 200 and displayed **Saved âœ“**. No article was
removed and no credential or separate hosting workaround was used. See
[follow-up evidence](../evidence/documentation/homepage-m92-followup.json).

The BrixCanvas project is `Engacer OS` (historically `Codename: Engine OS`), site ID `b66d0e83-7987-4856-b702-e8d93234b6cd`, initial preview slug `codename-engine-os-ltvck`. The homepage uses native Menu, Layout, Button, Text, Heading, Code and Alert Brix. Documentation belongs to the native Blog content model, grouped by handbook, roadmap, architecture, milestones, releases, developer guides and evidence. Native site-wide search reads article body text, titles and tags. No external website is the production origin.

The owner preferred the initial local prototype's appearance over the generated BrixCanvas template. `website/brix/design.mjs` records the replacement native composition: navy Menu Brix, light status strip, two-column introduction/terminal, three guide cards, scope notice and minimal footer. The layout uses ordinary nested Layout, Heading, Text, Code, Button and Alert Brix, not an HTML embed. Import individual sections through BrixCanvas's native **Paste Brix** operation using its `brixcanvas: 1` clipboard format; all children remain editable. The site uses the native minimal/Inter font palette and English public locale.

`python website/brix/check.py` checks anonymous HTTPS access, visible canonical source links, the complete article index, official release URLs and the final ISO checksum. It also verifies every frozen M4.5 evidence hash. Use the import payload matching the publication being checked; `--payload` selects another saved payload. Reports belong under `evidence/documentation/`, separate from OS runtime qualification.

`website/brix/build.mjs` reads committed Markdown and GitHub release metadata and creates `build/brix/site-content.json`. Every manual becomes an ordinary article with native heading, rich-text, code, image and divider Brix. Generated articles provide the documentation index and release downloads/checksums. Relative guide links resolve to native articles; source files and exact heading anchors retain canonical GitHub links. Each article identifies its source path and commit.

Run `node website/brix/build.mjs`. The converter uses the retained MIT-licensed Marked module in `website/public/vendor/`; upstream notices remain alongside it. Import through **Tools > Import content**. The native importer validates the post schema and merges new posts/categories by slug without overwriting existing posts. Subsequent automatic updates therefore need the content API rather than repeated imports.

## Brand and link audit

Current website navigation, article titles, authors, tags and source links use
**Engacer OS**, `engaceros.brixcanvas.com` and `enginsoysal/engacer-os`.
The publisher normalizes legacy website/repository URLs while preserving the
exact path, release tag, asset filename, source commit and fragment. Older guide
titles use the new brand with a historical label and a visible explanation;
original instructions and immutable evidence retain their original screen labels
and binary names. This avoids presenting an old installer as the current release.

Run `node --test website/brix/branding.test.mjs website/brix/sync.test.mjs` before
publication. `python -X utf8 website/brix/audit.py` crawls every generated article
and discovered public navigation page, records metadata and old-name contexts,
and checks canonical links. Its default reports go to ignored build outputs;
accepted OS proof is never overwritten by a website audit.
`python -X utf8 website/brix/audit_links.py --input build/brix/audit.json --output build/brix/link-audit.json` validates the observed repository objects, live release assets and external HTTP references. HTTP 308 redirects are followed on the pinned Python 3.10 host; redirect loops and missing pages remain failures. Vendor access refusals/timeouts are recorded as unverified, not mislabeled as working or broken. Share/message actions are never submitted. Public audit reports
belong in a new folder under `evidence/documentation/`.

## Automatic updates

`website/brix/sync.mjs` uses the existing BrixCanvas content API, restricted to this site's `read_content` and `write_content` scopes. It checks the expected site slug/name before writing, validates every slug ownership marker before the first mutation, preserves unrelated articles and spaces requests by at least 2.1 seconds. New content is created as a clearly marked empty draft and then filled with native blocks. A failed draft is recoverable only if that exact marker and empty body still match. Removed source documents become drafts; the publisher never deletes them. Every generated article is read back and verified.

The active `.github/workflows/brixcanvas-docs.yml` workflow runs on relevant `main` pushes, release publication/edits and manual dispatch. Repository variable `BRIXCANVAS_ENGINEOS_SYNC_ENABLED` is `true`; the site-specific credential is stored only as encrypted repository secret `BRIXCANVAS_ENGINEOS_KEY`. The owner approved creating this content-only key on 2026-11-06. The first real [GitHub publication](https://github.com/enginsoysal/engacer-os/actions/runs/42209026210) updated and read back all 55 articles successfully. See [workflow evidence](../evidence/documentation/github-sync-results.json). The key must never enter source, logs or public artifacts. Disable future synchronization by setting the variable to `false`; revoke access through this site's Integrations panel. Run `node --test website/brix/sync.test.mjs` and `node website/brix/sync.mjs --dry-run` without a credential to validate preparation.

Edit generated documentation in the canonical GitHub files. Local edits to generated article bodies will be replaced on synchronization; manually authored articles without the stable publisher ownership marker remain untouched. Page design, menus, site access and unrelated app settings are outside the publisher's scope. Public rendering can retain the previous cached article for up to 60 seconds after an API write; verification reads the native API directly.

Documentation and binaries remain canonical on GitHub. Native articles identify
their source commit and downloads link directly to official release assets.
M10 is the earlier qualified phase-1/2 virtual-device release; M11.6 is the tested
final desktop delivery and M12.0 is design-only development. Broader hardware and
general DOS/Windows compatibility remain open. Accepted releases, tags, hashes
and OS evidence are unchanged. Article/download updates are automatic; homepage
editing is a separate native Brix operation. Browser work uses only the
owner-authorized Edge extension or agent-owned browser. Historical guides,
downloads and publication evidence remain available.

### Website release acceptance

1. Push canonical documentation and verify the content-sync job succeeds.
2. Update the native homepage snapshot, current guide links and scope notice
   from the latest site version. Article synchronization does not perform this step.
3. Confirm native Save succeeds, then inspect a fresh public page, current
   guide/download destinations, exact hashes, article retention and responsive layout.
4. Record website evidence separately from OS qualification. A failed Save or
   an article-only sync must never be reported as a completed homepage update.

## Correction of the earlier hosting approach

The initial implementation incorrectly used separate Sites/Azure hosting. The owner explicitly corrected this: build and publish in BrixCanvas. The separate GitHub deployment workflow is disabled and removed; both affected Front Door routes are restored to their original `securityRelay` rule set. Existing BrixCanvas routing/TLS is the production path. Do not reinstate separate hosting or change unrelated application routes.

`website/public/`, `website/build.py` and `website/check.py` are retained prototype artifacts, not the production BrixCanvas site. Earlier reports under `evidence/documentation/` describe that historical approach only. Keep new native site evidence separate from those reports and frozen OS acceptance evidence.

Use an agent-owned browser or the Edge extension for browser work. The owner explicitly prohibits taking over the desktop, mouse or keyboard without separate permission.

## Historical M7.2 delivery

Current guides focus on the redesigned installer, immediate real persistent Files desktop and the prepared VMware ZIP. Native downloads prefer m72-v0.7.2 and keep historical files/checksums visible. Home retains the preferred editable native Brix design, with M7.2 setup/recovery links and explicit CD-versus-SATA restart guidance. The content publisher handles committed English Markdown and release assets automatically; homepage design still requires an authorized native Brix edit. New verification uses M72-VM-v1 acceptance and preserves prior proof. [Current tutorial](../docs/handbook/install-m72.md), [folder guide](../docs/handbook/desktop-m72.md), [recovery](../docs/handbook/recovery-m72.md).

## Historical M7.3 delivery

Native downloads prefer m73-v0.7.3, including the matching VMware ZIP, full notices and SHA256 values. All committed English Markdown, including the new installation/desktop/recovery and graphics/design review documents, synchronizes into native Brix articles. The homepage keeps the approved native composition and points to M7.3 setup/recovery. Its manual native Brix edit follows the content-sync jobs so optimistic site versions do not conflict. New public readback verifies every canonical source commit and frozen M73-VM-v1 proof; earlier release assets/proofs remain unchanged. [Current guide](../docs/handbook/install-m73.md), [desktop](../docs/handbook/desktop-m73.md), [recovery](../docs/handbook/recovery-m73.md).

## Historical M7.4 application delivery

Native downloads prefer m74-v0.7.4 and its prepared VMware ZIP. English
installation/app instructions, format limits, package ownership, resource
figures and exact acceptance synchronize automatically from GitHub. An M7.4
homepage snapshot and app-guide card retain the approved native composition
in `website/brix/design.mjs`; native publication/readback is recorded separately
from article synchronization. [Install](../docs/handbook/install-m74.md),
[apps](../docs/handbook/apps-m74.md), [release](../docs/releases/m74-v0.7.4.md).

Publication readback: both M7.4 GitHub content-sync jobs succeeded. All 33
public release asset digests and sizes match the local qualified artifacts; see
[publication proof](../evidence/documentation/m74-release-publication.json).
At that delivery the public homepage remained at M7.3: the native editor
rejected Save twice. Edits were retained for recovery and no successful
homepage publication was claimed. The 10 November follow-up above resolves
this historical homepage-only blocker separately from article synchronization.

## M7.5 installation follow-up

Native downloads prefer m75-v0.7.5 when the release is published. The updated
English installer manual, seven-step reference review, exact acceptance and
restart guidance synchronize from GitHub. The VMware ZIP instruction now ends
with Restart to Engine OS; matching media may stay connected. Homepage editing
is separate from article publication; no new successful homepage edit is claimed.
[Current installation guide](../docs/handbook/install-m75.md),
[release](../docs/releases/m75-v0.7.5.md).

## M8 first original Windows application

Native downloads prefer `m8-v0.8.0` after publication, with its tested VMware ZIP,
ISO, hashes, notices and original 7-Zip corresponding source. Committed English
installation, app, architecture and recovery instructions synchronize through
the existing content-only GitHub Actions publisher. The downloads article states
the exact 7-Zip console profile and its limitations. Existing-ZIP update is not
qualified; sample tasks choose fresh output names. Homepage composition remains
a separate native Brix edit; article synchronization does not prove a homepage
redesign. [Installation](../docs/handbook/install-m8.md),
[Windows app guide](../docs/handbook/windows-apps-m8.md),
[release](../docs/releases/m8-v0.8.0.md).


## M9 graphics-first delivery

After publication, downloads prefer `m9-v0.9.0` and its matching ISO/VMware ZIP.
The current English installation guide explains automatic supported VMware
graphics/pointer binding, RAM-buffer accounting, firmware-resolution limits and
the retained original Windows console profile. Broader M9 hardware support
remains in progress. Article/download synchronization does not edit the native
BrixCanvas homepage. [Guide](../docs/handbook/install-m9.md),
[scope](../docs/milestones/m9.md), [release](../docs/releases/m9-v0.9.0.md).

## M11 reader navigation

The public homepage leads with the latest completed M11 stage and a clearly
labeled native VM capture. The owner's M11.4 clarification requires a visible
GitHub stage release and matching test media after each remaining stage, with
its actual qualification. The downloads selector requires the matching ISO,
VMware ZIP and build manifest before promoting a stage. Final M11.6 regression has its own exact-artifact acceptance. Update the homepage after each ordered stage; a GitHub
article sync alone does not change the native homepage sections.

The Documentation index is ordered by reader task: Start here, current M11
work, daily use/customization, architecture/development, roadmap/evidence,
website maintenance, then the historical archive. Curated current installation
and Files guides come before technical and historical material. Numeric titles
sort naturally and every generated article appears exactly once. The publisher's
navigation tests preserve this order and keep uncategorized references visible.

The historical M11.4 publication changed the full homepage image/feature card to native windows/Appearance,
links its current installation guide and release, labels M10 as historical and
keeps Files/Start/windows user guides before technical and archived articles.
The publisher tests cover release-asset completeness and source ownership.
Record the successful Actions sync, native Save, fresh anonymous home/guide/index/
downloads readback, image readiness and official asset SHA256 readback under
`evidence/M11/4` before proceeding to M11.5. Never save a stale editor blog
snapshot after CI: reload the editor after synchronization first.

M11.5 promotes the new eight-step installation guide and exact release, updates
the native homepage feature/capture and archives the older M11.4 install guide.
The new navigation test keeps previous stage guides out of Start here. Its
source, native acceptance and public publication readback are in `evidence/M11/5`.
Always reload the editor after the final GitHub Actions sync, then replace the
four native homepage sections and verify Save plus fresh public content. After
verified GitHub source/evidence/assets publication, the owner's temporary local
build directory can be removed without removing canonical source or evidence.

M11.6 promotes FINAL media and its current guide after the matching 36 native
report groups and 14 VMware controller/starter profiles pass. Its homepage image
is the actual final `evidence/M11/6/setup/vmware/first-start-guide.png`. Full
public source/article/homepage/download readback belongs under `evidence/M11/6`;
keep failed diagnostics separate from accepted runtime and publication checks.

## Ordered M12 release publication

M12 follows its nineteen ordered stages. A native stage closes matching source,
media, tests, English manuals, GitHub assets and the whole public site before
the next implementation. M12.0 remains a design-only record. The milestone
progress file and handbook index identify the current scoped native download;
the M9/M11 sections above describe their historical deliveries.

After native acceptance and visual review, prepare the twenty matching assets
with `tools/release/m12_assets.py`, commit the source/evidence/manuals and create
UTF-8 pinned notes with `tools/release/m12_notes.py`. Run
`python tools/release/publish12.py --stage N` for local read-only validation, then
the same command with `--publish` for the authorized public delivery. It checks
the preceding publication, compiled Git bytes, current commit, notes, exact
asset sizes and SHA256 digests before promoting a complete draft. A partially
uploaded draft can resume only when its existing source, notes and assets match.
An already-public release is immutable. These checks replace error-prone manual
asset selection; they do not replace independent public downloads or site review.

Run `tests/m12/downloads.py` to inspect all public assets and independently
download/extract/hash the VMware ZIP and embedded ISO. Wait for the final
matching-source Brix publisher run. Reload the native editor, replace its four
current homepage roots, explicitly Save and observe Saved. Verify desktop/mobile
home, actual image readiness, documentation reader order, current pinned guide,
download targets/checksums and every generated article/link. Retain failed reads
and fresh successful retries. `tests/m12/close_stage.py` closes the stage only
when the native, GitHub, workflow, download and public-browser proofs match.
Article synchronization by itself is not complete homepage publication.

## Bounded download history and immutable source

The current download page contains the selected qualified release. Historical
assets and complete checksums remain on linked, numbered archive pages, with
Back/Previous/Next navigation and at most eight historical releases per page.
Every generated article is checked before writes for at most 240 KiB of JSON
and 500 blocks. This avoids a growing all-release article exceeding the scoped
API request bounds; it does not change shared BrixCanvas platform limits.

Release events pin canonical Markdown and source links to their full
`GITHUB_SHA`, even if a later publisher-only correction exists on main. The
publisher fetches that exact public commit if a shallow checkout lacks it.
Ordinary push/manual runs read current HEAD. A local reproduction may set
`ENGACER_DOCS_REF` to a full 40-character commit. The payload records both
`source_commit` and `publisher_commit`; OS media, tags and release notes remain
immutable. Record both references when a failed release publication is retried
with corrected tooling. Never label new tooling as part of the old OS bytes.

Archive creation retains the same ownership/collision and empty-draft recovery
checks as other generated posts. Removed generated archive pages become drafts;
unrelated author pages are never removed. Check every archive and download link
in the final public crawl, not only the current release shortcuts.

Generated download and archive posts supply an explicit excerpt so promoting an
owned empty draft also replaces its temporary draft marker. Final readback
compares every published field and reports mismatched field names without
printing an entire archive body. This check must pass before homepage Save.

Historical early M14.7 development update (superseded by current native acceptance above): the production deferred dispatcher passes 189 original WiX action calls on native threads, including checked failures and authored Continue handling, with zero retained process-group pages. Own bounded command utilities pass byte-exact copy/deletion and refusal cases. Full authored installation, durable writes and recovery remain pending; M14.6 is still the qualified download. See docs/architecture/msi-m147.md and evidence/M14/7/development/wix-threads-native-351.
