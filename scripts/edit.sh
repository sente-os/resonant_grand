#!/bin/bash
# The source of a port as one tree, to work on: scripts/edit.sh open PORT
# unpacks its first archive into out/edit/PORT, a repository whose only commit
# is the author's, with our changes over it. scripts/edit.sh save PORT writes
# them back: what is ours alone to the port's files/, the rest to haiku.patch.
set -euo pipefail
cd "$(dirname "$0")/.."
action=${1:?open or save} port=${2:?a folder of package/ports}
recipe=$PWD/package/ports/$port tree=$PWD/out/edit/$port
[ -f "$recipe/source" ] || { echo "No port $port in package/ports." >&2; exit 1; }
case $action in
open)
	[ ! -e "$tree" ] || { echo "$tree is open already: save it, or delete it." >&2; exit 1; }
	read -r url sum _ < "$recipe/source"
	archive=out/archives/${sum:0:12}-${url##*/}
	mkdir -p out/archives
	[ -f "$archive" ] || { curl -fsSL -o "$archive.part" "$url" && mv "$archive.part" "$archive"; }
	echo "$sum  $archive" | shasum -a 256 -c --quiet -
	mkdir -p "$tree"
	tar -xf "$archive" -C "$tree" --strip-components 1
	cd "$tree"
	git init -q
	git add -Af
	git -c user.name=source -c user.email=source@localhost commit -qm "The author's source"
	[ ! -f "$recipe/haiku.patch" ] || git apply "$recipe/haiku.patch"
	[ ! -d "$recipe/files" ] || cp -R "$recipe/files/." .
	echo "$tree"
	;;
save)
	cd "$tree"
	git diff --no-ext-diff --no-color --diff-filter=a > "$recipe/haiku.patch"
	[ -s "$recipe/haiku.patch" ] || rm "$recipe/haiku.patch"
	rm -rf "$recipe/files"
	git ls-files -o --exclude-standard | while IFS= read -r file; do
		mkdir -p "$recipe/files/$(dirname "$file")"
		cp "$file" "$recipe/files/$file"
	done
	git -C "$recipe" status --short .
	;;
*) echo "open or save, not $action" >&2; exit 1 ;;
esac
