# Build your own Engacer OS distribution


## Check a distribution before compiling

Use the [B06 desktop preview and build checks](../roadmap/b06.md). In the activated B03 Python environment run `python tools/build/m14_local.py --check --profile distros/lumen.json`. This checks the selected recipe, its data files, the host and committed sources without creating media. Remove `--check` to compile the distribution. Use separate checkouts for different profiles because the local output names are shared.

## A complete second distribution

Follow the [Lumen example](../roadmap/b04.md) to build your own profile, install it and check the result after two disk-only starts. See the [recipe](../../distros/lumen.json) and [installed desktop](../../evidence/b04/06-welcome.png).

## Redistributing a build

Read the [component review](../roadmap/b05.md) and distribute the matching source and notices with the media. The B03 and B04 examples include a separate 7-Zip MSI with additional terms. Regenerate the inventory for a modified build.

## Local desktop build

Start with the [B03 clean checkout guide](../roadmap/b03.md). Build the stock desktop and check the media before changing the profile. The historical examples below use older versions and tooling.

## Historical M14.11 desktop edition

Start from **M14.11** to build an edition with your own name, welcome text,
colors and optional native applications. Start with one visible change, such as
the accent color, and carry it through a VM test before changing more.

| Recipe field | Accepted values and purpose |
| --- | --- |
| `schema` | `3` for the M14 desktop recipe with app selection. |
| `id` | Starts with a lowercase ASCII letter, then lowercase letters, digits or hyphens. Up to 24 characters. |
| `name`, `version` | Printable ASCII. Maximum lengths are 32 and 16 characters, respectively. |
| `welcome`, `desktop.tagline` | Printable ASCII first-start strings up to 76 and 48 characters, respectively. |
| `accent`, `desktop.wallpaper` | Hex RGB strings such as `"#087e78"`. |
| `desktop.dark` | A JSON boolean selecting the default window palette. |
| `desktop.applications` | Unique supported native app IDs from the M14 profile or catalogue. |
| `desktop.calculator` | A JSON boolean. Set it to true exactly when `calculator` is in the app list. |
| `packages` | Up to eight unique data package IDs under `distros/packages/`. |
| `files` | Additional data records with only `source` and `target` fields. |

![Stock M14.11 desktop showing a saved dark appearance](images/m1411/saved-appearance.png)

These commands use PowerShell and the verified Windows host tooling. Install the [pinned host tools](../../tools/README.md). Use a **separate checkout** and a distinct output revision so that custom builds cannot overwrite accepted release media or an active development checkout:

```powershell
git clone -c core.autocrlf=false --branch m1411-v0.14.11 --single-branch https://github.com/enginsoysal/engacer-os.git my-engacer-edition
cd my-engacer-edition
python -m pip install --require-hashes --no-deps --no-compile --target tools/local/python -r tools/requirements.txt
New-Item -ItemType Directory -Force build
$editionBuildRoot = Join-Path $env:LOCALAPPDATA 'EngacerOS\Build\my-edition\m14'
New-Item -ItemType Directory -Force $editionBuildRoot
New-Item -ItemType Junction -Path build/m14-native -Target $editionBuildRoot
Copy-Item distros/engacer-desktop-m14.json distros/my-edition.json
```

The external directory intentionally ends in `m14`: the current builder selects semantic font and embedded application variants using that internal build-directory name. Keep large scratch output outside OneDrive. A future builder should make this explicit rather than depend on a directory name.

Edit `distros/my-edition.json`. Give it your own `id`, `name`, `version`, welcome text and appearance. Schema 3 supports the accent, wallpaper color, light/dark default, tagline, optional native application IDs and bounded data packages. Keep `desktop.calculator` consistent with whether `calculator` appears in `desktop.applications`. Remove optional apps from that list to omit them from the edition's initial app selection; keep required Files, Settings and shared services intact. The retained `m12-desktop-guide` package name is an internal identifier, not a different OS version.

Commit your edited recipe and any changed build/package inputs in your separate checkout before building. The M14 integrity guard requires every compiled input to match a committed Git blob; an untracked or uncommitted recipe is refused. This local commit does not publish your edition. Save the recipe as UTF-8 with LF line endings so the working copy matches its committed bytes:

```powershell
git add distros/my-edition.json
git commit -m "Configure my Engacer OS edition"
```

If you changed package source files as well, include those specific files in the commit. If the builder reports that bytes differ from the commit, check the named file for uncommitted changes or Windows CRLF line endings. Then validate the copied profile and build the M14 feature set using its existing builder entry point:

```powershell
python -c "import sys; sys.path.insert(0, 'tools/build'); from pathlib import Path; from distro import load; p=load(Path('distros/my-edition.json'), desktop=True, standard_apps=True, windows=True); print(p['id'], p['version'])"
python -c "import sys; sys.path.insert(0, 'tools/build'); from pathlib import Path; from m6 import build; build('custom', Path('distros/my-edition.json'), m14=True)"
```

Outputs include `dist/EngacerOS-M14CUSTOM.iso` and the matching manifest/checksums. `m6` is the shared build module's historical name; `m14=True` selects the current M14 feature set. Do not use its standalone M6 CLI to build an M14 edition. Do not run `tools/build/m14.py --stage 11` over an accepted stage: that publisher-oriented command deliberately refuses accepted output.

Profile validation checks recipe fields; it does **not** prove a custom ISO boots or that changed apps work. Install your edition in a disposable VM, restart with the ISO connected, then boot independently without it. Test every changed default/application set and your display/RAM profiles before sharing it. The stock release's acceptance does not transfer to changed media. [M14.11 installation](install-m1411.md), [release scope](../releases/m1411-v0.14.11.md), [desktop use](use-m1411.md).

Saved per-user preferences can override distribution defaults. Changing a profile does not add unsupported Windows APIs, hardware drivers, arbitrary font plugins or executable package hooks. Destructive storage consent and protected core ownership remain enforced. Distribute source, licenses and third-party notices with your edition.

## Worked example: Engacer Handbook Edition

This example starts with the published M14.11 source tag. The copied
profile keeps its application set and changes these values.

| Recipe field | Example value |
| --- | --- |
| `id` | `handbook-demo` |
| `name` | `Engacer Handbook Edition` |
| `welcome` | `Welcome to the Engacer Handbook Edition.` |
| `desktop.tagline` | `A custom Engacer OS distribution` |

Boot the custom ISO with QEMU and a new 2 GiB virtual SATA disk. The
example used UEFI, 128 MiB of configured RAM and a 1280 × 800 display.
Install, choose **Finish** and check that the installed desktop opens.
Disconnect the ISO in the VM, keeping the disk and firmware state. Boot
from that disk twice. The capture report records the custom build ID,
its ISO digest and the genuine screenshots from these sessions.

The compact Setup sidebar shortens long distribution names. The main
Welcome heading in this build still uses the Engacer OS installer text.

![Setup booted from the custom Handbook Edition ISO](images/m1411/distro-setup.png)

![Installed Handbook Edition desktop after setup](images/m1411/distro-first-start.png)

![Start after the first independent boot without the ISO](images/m1411/distro-disk-boot-1.png)

![Start after the second independent boot without the ISO](images/m1411/distro-disk-boot-2.png)

[Example build and capture receipt](images/m1411/distro-captures.json)

## Worked example with optional apps and a data package

For the **Engacer Lab** example, copy the stock profile to
`distros/engacer-lab.json`. Set `id` to `engacer-lab`, `name` to
`Engacer Lab`, `accent` to `#8f78db` and `desktop.dark` to `true`.
Remove `calculator` from `desktop.applications` and set
`desktop.calculator` to `false`. Keep the stock package and append
`lab-guide` to `packages`.

Create `distros/packages/lab-guide/LabGuide.txt` as a UTF-8 text file
with an LF line ending. Add `distros/packages/lab-guide/package.json`:

```json
{
  "schema": 1,
  "id": "lab-guide",
  "files": [
    {
      "source": "packages/lab-guide/LabGuide.txt",
      "target": "/Users/test/Documents/LabGuide.txt"
    }
  ]
}
```

Source paths are relative to `distros/`. Targets may be below
`/Users/test/Documents/`, `/Users/test/Downloads/`,
`/Users/test/Pictures/`, `/Users/test/Music/` or
`/Data/Packages/`. Setup places the profile folders under the selected
local account name. Each path component can be up to 63 UTF-8 bytes
and the entire target up to 255 bytes. Duplicate targets are refused.
The combined profile and packages may define up to 32 files, each up
to 48 KiB. Data package records have no executable installation hooks.

Commit the profile and package files. Use the same build command as
above with revision `lab` and the path `distros/engacer-lab.json`.
Install `dist/EngacerOS-M14LAB.iso` using a fresh VM disk. In the
example, both independent disk-only boots passed. Files showed the
data package file in Documents and Start returned zero results for
Calculator. The test read back the packaged document's exact bytes.

![Setup uses the Engacer Lab name and accent](images/m1411/distro-lab-setup.png)

![The Lab edition desktop opens with the profile's dark palette](images/m1411/distro-lab-desktop.png)

![The supplied document appears after the first Lab disk-only boot](images/m1411/distro-lab-disk-boot-1.png)

![The Calculator search returns zero results after the second Lab disk-only boot](images/m1411/distro-lab-disk-boot-2.png)

[Lab build and capture receipt](images/m1411/distro-lab-captures.json)

### Package your verified edition

Keep the ISO, its build manifest and SHA-256 list together. Record the
source commit and the VM configurations and tasks you actually tested.
Include the licenses and third-party notices that apply to the source
and redistributed assets. Use your edition's own version and release
notes so users can verify that the downloaded files match your build.

## Historical M11 desktop edition

Start from `distros/engacer-desktop.json`, select your own profile ID in a separate
checkout and build a distinct recipe:

```powershell
python tools/build/m11.py --profile distros/my-edition.json --revision custom
```

Outputs use `EngacerOS-M11CUSTOM`. Keep accepted STAGE1/STAGE2/STAGE3/STAGE4 media
unchanged and qualify your changed recipe independently. Schema 3 controls the
name/version, welcome message, accent, wallpaper, light/dark default, optional
native apps and bounded data packages. `m11-desktop-guide` supplied that edition's
offline Welcome text and original sample media; it is not a dependency of the
kernel or desktop. Omitting a guide or optional Calculator must not remove Files,
Settings or required shared services. Destructive-operation guards stay enforced.

The native Appearance and Start customization routes save per-user choices
separately from distribution defaults. [Window/appearance guide](windows-m11.md),
[Start categories and pins](start-m11.md), [historical M11.4 install guide](install-m114.md).
Changing branding or theme does not grant unsupported hardware capabilities,
arbitrary driver plugins, Windows APIs or a different kernel at runtime.

## Historical M10 hardware edition

Start from `distros/engacer-hardware.json`. In a separate checkout choose your own
profile ID and use `python tools/build/m10.py --profile distros/my-edition.json --revision custom`.
New outputs use `EngacerOS-M10CUSTOM`; do not overwrite the standard candidate or
accepted earlier releases. Qualify changed recipes independently. The schema-3
optional apps, theme, account defaults and bounded data packages remain configurable.
Settings, Files, required services and destructive-operation guards remain protected.
The built-in device/USB guide is a separate data package. Changing identity does
not grant unsupported hardware capabilities. [M10 install guide](install-m10.md),
[hardware design](../architecture/hardware-m10.md).

## Historical profiles below

The remaining sections document older Engine OS releases. Their original names,
commands and profile files deliberately match those releases. For a new current
Engacer OS desktop distribution, use the M14 instructions above.

## Historical M9.2 hardware edition

Start from `distros/engineos-hardware.json`. Use a separate checkout for a custom edition, keep a distinct profile ID and build with `python tools/build/m92.py --profile distros/my-edition.json --revision custom`. The custom suffix produces separate `EngineOS-M92CUSTOM` media; qualify that edition independently. Do not overwrite the accepted standard release or infer that its checks qualify a changed profile.

The schema-3 optional application list, accent, account defaults, welcome text and bounded data packages retain their validated contracts. The hardware guide is a separate data package. Files, Settings, shared services and destructive-operation guards remain required; removing Calculator does not remove them. Controller binding is automatic and follows native capabilities rather than an editable bus-name allowlist. Arbitrary driver plugins, alternate kernels at runtime and a general application package ecosystem remain separate work.

[Current installation/controller guide](install-m92.md), [storage decisions](../architecture/storage-m92.md). The older build commands below describe their named historical profiles.

## M7.4 standard application profiles

For the historical M7.4 app suite, use `python tools/build/m74.py`. The standard
schema-3 profile is `distros/engineos-apps.json`. Its `desktop.applications`
list selects implemented optional package IDs; Files, Settings and shared
services remain required. Keep the legacy `calculator` default consistent with
the list. The simplified wizard exposes the guide, account and accent; change
apps later through Settings or Software Manager.

`distros/engineos-minimal-apps.json` selects no optional apps. Build separate
example media with `python tools/build/m74.py --profile distros/engineos-minimal-apps.json --revision minimal`.
Native acceptance boots that image, verifies all sixteen omissions, installs
each package offline through Settings and opens them after independent disk
startup. Omission disables the frontend/worker installation; trusted broker
code and retained offline sources remain. The standard suite also verifies
removal/reinstall and private-data retention.

Appearance fields and data-only packages keep their existing behavior; schema
3 also permits tutorial content in Downloads, Pictures and Music. There are no
arbitrary executable hooks. A recipe cannot bypass storage consent or remove
protected core services. [Fields, app IDs and instructions](apps-m74.md#build-a-distribution-with-a-different-application-set),
[ownership and memory choices](../architecture/applications-m74.md).

The profiles below describe their historical milestone tools and artifacts.

## M7.3 smooth native UI profile

Build the new visual release with `python tools/build/m73.py`. Its separate
default is `distros/engineos-polished.json`, version 0.7.3, with a readable
welcome guide and the existing schema-2 appearance/content fields. Use a copied
profile and `python tools/build/m73.py --profile distros/engineos-polished.json --revision custom`
for separate output names. The native wizard uses the profile's name and
welcome text; the Engine OS profile retains the Engine OS product name.
Desktop accent, light/dark defaults, wallpaper, tagline and data packages retain
their implemented effects. Existing saved preferences win during an update.

Smooth Inter coverage and supported display sizes are compiled into this UI,
rather than exposed as arbitrary font/theme plugins. Source forks remain
possible; a changed font/rasterizer requires a reviewed license/provenance lock
and new native qualification. [Graphics decisions](../architecture/graphics-m73.md).
Profile validation alone does not qualify a custom ISO, and core storage consent
cannot be disabled by a recipe. Earlier profile examples below retain their
original milestone/build tools.

## M7.2 desktop-first profile

Build with `python tools/build/m72.py`. The current default is `distros/engineos-workspace.json`: Engine OS, light windows, mint accent, a teal wallpaper and no installed Calculator by default. The same validated schema-2 profile fields remain available. Use `python tools/build/m72.py --profile distros/engineos-workspace.json --revision custom` for separately named media; edit a copied profile to choose actual defaults/content. The desktop remains independent of Calculator, and optional app expansion is not this release's focus. The simplified wizard exposes the guide, account and accent; Calculator selection is controlled by the distro profile rather than cluttering setup. Existing saved appearance wins during update. Core disk consent and firmware boot registration cannot be disabled through a theme. Profile validation is not proof that an arbitrary custom image boots; qualify each image. [Desktop choices and limits](../architecture/desktop-m72.md).

## M7.1 installer and desktop profiles

Build the current disk-manager media with `python tools/build/m71.py`. Standard uses `distros/engineos-disk.json`; the separately installable Night example uses `python tools/build/m71.py --revision night --profile distros/engineos-disk-night.json`. Both identify version 0.7.1 and retain the Engine OS name. The same implemented schema-2 appearance/optional-app fields below apply; disk consent, protected partitions and core checks cannot be removed by a profile. The final M7.1 custom gate qualifies real Night installation/defaults, Calculator omission/reinstall and restart persistence. Historical M7 profiles/artifacts remain unchanged.

## M7 native desktop profiles

M7 adds validated schema-2 desktop defaults. The standard profile is `distros/engineos-desktop.json`. The separate `distros/engineos-night.json` example retains the Engine OS name, uses dark windows, a lavender accent and a plum background, and leaves Calculator uninstalled by default. The offline package cache remains available for later installation. Build it with:

```powershell
python tools/build/m7.py --revision night --profile distros/engineos-night.json
```

This produces `dist/EngineOS-M7NIGHT.iso` and its own manifest. Fresh installation applies the actual desktop defaults; updating an existing installation does not silently remove an already installed optional app or overwrite saved personal preferences. The wizard permits changing Calculator and guide selection before disk writes.

Schema 2 retains the schema-1 identity/data fields and requires exactly one `desktop` object with boolean `dark` and `calculator`, a six-digit `wallpaper` colour, and a printable `tagline` of at most 48 characters. Accent, installer/distribution name, welcome text and selected data packages remain implemented fields. Unknown options, non-boolean toggles, arbitrary hooks and core-removal fields are rejected. Historical data-only builds refuse schema 2. Core boot/storage checks and TLS policy cannot be bypassed by a profile.

Host schema checks and native Night installation/defaults, absent Calculator, real Editor save, offline reinstall and detached restart are exercised in the [custom-profile report](../../evidence/M7/distribution/results.json). Final release identity remains governed by aggregate acceptance. [M7 status](../milestones/m7.md).

## M6 native installer distributions

M6 extends the recipe into its native wizard and installed volume: branding/accent, default guide selection and selected data files affect the real image. User template paths below `/Users/test/` map to the account selected in the wizard. The sample `distros/engineos-minimal.json` keeps the Engine OS identity and excludes guide data by default. Build it with `python tools/build/m6.py --revision minimal --profile distros/engineos-minimal.json`. The separate output is `dist/EngineOS-M6MINIMAL.iso`; this does not replace the main standard media.

The main build command is `python tools/build/m6.py`. Current schema-1 recipes remain data-only: no executable packages, arbitrary shell hooks, desktop themes or ignored runtime options. M6 bounds template target paths to leave room for the selected account name; original data files retain the recipe size bound. The base user volume supports much larger streamed files. The native executable-package/desktop component model belongs to M7 and later application work. Qualification of the actual custom ISO is part of M6; a validated JSON recipe alone is insufficient.

## Historical M5.1 recipes

The Forge example below belongs to the immutable M5.1 demonstration. At the M6 release, the default identity was Engine OS; its Minimal profile remains historical. Use the M10 Engacer OS profile above for new work.

M5.1 provides working recipe-based ISO customization. It does not require changes to kernel code for branding, accent, welcome text or included data files. Both the example **Forge Community OS** and the standard edition are built and booted during qualification.

## Build the example

Use the repository's [pinned Windows build environment](../../tools/README.md), then run from the repository root:

```powershell
python tools/build/m51.py --profile distros/forge.json --validate-only
python tools/build/m51.py --profile distros/forge.json
```

Outputs: `dist/profiles/forge/EngineOS-forge-M51.iso`, USB image, kernel artifacts, `build-manifest.json` and `SHA256SUMS.txt`. Boot its ISO using the [same VMware setup](install-m51.md). It has its own name, orange accent and an additional `Developer.txt`. Those selected files are also placed in an actual installed system.

## Make your recipe

Copy `distros/forge.json` to a new file under `distros/`. Choose a unique lowercase ID; reserve `engineos` for the standard release. The strict version-1 fields are:

```json
{
  "schema": 1,
  "id": "my-edition",
  "name": "My Community OS",
  "version": "0.5.1",
  "welcome": "Welcome. Choose an option below.",
  "accent": "#44bbaa",
  "packages": ["welcome-guide"],
  "files": []
}
```

Name/version/welcome are printable ASCII with maximum lengths 32/16/76. Accent is a six-digit RGB colour. Package IDs name existing manifests under `distros/packages/<id>/package.json`. These are **data packages**, not installable Windows/Linux applications or a dependency-resolving package manager.

Add a file through `files`, for example:

```json
{"source":"packages/developer-notes/content.txt","target":"/Users/test/Documents/MyNotes.txt"}
```

Sources are relative to `distros/` and must resolve inside it. Additional targets must be inside `/Users/test/Documents/` or `/Data/Packages/`; no traversal, duplicate targets or host absolute paths. Maximum eight packages and 32 files, each at most 48 KiB. Add a data package by following the two included package manifests. No executable hooks or arbitrary shell commands are supported.

Build with `python tools/build/m51.py --profile distros/my-edition.json`. The output directory follows the profile ID, so keep IDs unique. The manifest records source/input/file SHA256 and build identity; the live and installed filesystem records the recipe at `/System/Distro/profile.json`. Changing selected profile content changes the build identity. Boot repair requires that same distribution/build ISO.

## Beyond the implemented profile fields

MIT source permits forks and component changes. The native desktop is implemented; arbitrary compositor/shell replacement, language packs, new executable packages and runtime plugin customization need their own contracts before becoming profile choices. Unknown fields/packages are rejected, rather than silently accepted. Disk review, confirmation and recovery guards stay mandatory in every profile. [Product principles](../architecture/product-principles.md), [historical M5.1 contract](../milestones/m5.1.md).


## M8 Windows-console edition

Start from `distros/engineos-windows.json` and build with `python tools/build/m8.py --profile distros/my-edition.json`. The schema-3 `desktop.applications` list accepts `windows` as the optional Windows Apps frontend in an M8 build. Appearance, native optional apps and bounded data files retain their validated profile fields. Removing the frontend does not remove the desktop or other native apps.

The reviewed original MSI is a separate, digest-pinned boot module and is copied to Downloads during installation; it is not an arbitrary executable profile hook. Changing the supported foreign runtime/package requires source and acceptance work. Windows Apps currently accepts only the reviewed 7-Zip package. The supplied Windows guide is a separate data package, preserving historical release inputs. [Runtime design](../architecture/windows-runtime-m8.md), [first-profile limits](../milestones/m8-msi.md).
