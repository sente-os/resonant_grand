# AGENTS.md

Others' apps, ported to Haiku and air/OS: recipes and patches, in shell and in
each app's own language. `README.md` says what a port's folder holds.

## Rules

- **What belongs here** is another's app that a person finds in the store by
  itself. A part of an app of ours, as Games' engines are, is in that app's
  `package/ports/`; an app of ours on another's engine is a repository of its
  own.
- **The author's source is never kept here**, only its address and SHA-256. A
  port's folder is named as its package is.
- **Change as little of the author's as does it.** What Haiku needs goes in
  `files/`, behind what the author calls already; `haiku.patch` is for the
  joins. A fault of the author's own is fixed in the patch, and the recipe
  says so.
- **Work in `out/edit/<port>`**, then `scripts/edit.sh save`. A patch is not
  edited by hand.
- **Before a port is begun**, its licence, and that of every firmware, sound
  and picture it carries, is read: what may not be passed on is not packaged.
- **The app stays its author's**: its name, design and About. The packager
  alone is Sente.
- **A new version of the author's** is a new line in `source` and `VERSION`,
  with `REVISION` at 1; a change of ours alone raises `REVISION`.

CI builds the ports a change touches, which shows only that they build. Each
is run in a guest before a release: Resonant Grand checks itself, with
`"Resonant Grand" --selftest <folder>`.

A release (*Release a port*) does not yet put a port in the store:
sente-os/packages takes one for a part of an app, with no page, icon or
categories. It is to learn that those of this repository are apps.
