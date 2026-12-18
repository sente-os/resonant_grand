# AGENTS.md

Resonant Grand is Nefoxya's app, in C++, brought to Haiku and air/OS: a pinned
source, and our changes to it.

## Commands

```sh
scripts/build.sh airos-arm64    # a package, in out/airos-arm64/packages
scripts/build.sh haiku-x86_64
scripts/edit.sh open            # the source as one tree, in out/edit
scripts/edit.sh save            # that tree's changes, back to package/
```

Building needs Podman and a checkout of sente-os/packages, `../packages` or
`PACKAGES`.

## Layout

```
package/source        the author's source, by address and SHA-256, and what
                      else the build needs
package/haiku.patch   our changes to the author's files
package/files/        the files we add to them
package/music/        the pieces that come with it, with their own licence
package/build.sh      its recipe; sente-os/packages builds it, on Linux
package/*.rdef, package/pictures/
                      its signature, file types and icon
scripts/              to build it, and to work on its source
```

## Rules

- **The author's source is never kept here**, only its address and SHA-256.
- **Change as little of the author's as does it.** What Haiku needs goes in
  `package/files/`, behind what the author calls already; `haiku.patch` is for
  the joins. A fault of the author's own is fixed in the patch, and the recipe
  says so.
- **Work in `out/edit`**, then `scripts/edit.sh save`. The patch is not edited
  by hand.
- **The app stays its author's**: its name, design and About. The packager
  alone is Sente.
- **What comes with it is free to pass on**: the licence of a sound, a picture
  or a piece is read before it is added, and goes in the package.
- **A new version of the author's** is a new line in `package/source` and
  `VERSION`, with `REVISION` at 1; a change of ours alone raises `REVISION`.
- A release is made by hand, *Release Resonant Grand* in its Actions.
  `CHANGES.md` has an entry for it, which is its notes, by version and
  revision: `## 12.1.0-5 (2026-12-20)`. A change a user meets adds its line
  there in the same commit, under `## Unreleased` until the version is set.

## Trying it

CI shows only that it builds. Before a release it is run in a guest, where it
checks itself: `"Resonant Grand" --selftest <folder>`, from a copy in another
place than the installed one if that is open, as it starts once alone.
