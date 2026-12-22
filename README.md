# Resonant Grand

**A concert grand piano for [Haiku](https://www.haiku-os.org).**

This is the Haiku port of
[Resonant Grand](https://github.com/cyrcule/ResonantGand), a concert grand
created by Nefoxya. The instrument is all theirs; Sente made it run on Haiku. No
recordings of a piano are used: every note is worked out as you play it, from
the hammer and the strings to the room around them. So you can change the piano
itself, and hear the difference at once.

[![ci](https://img.shields.io/github/actions/workflow/status/sente-os/resonant_grand/ci.yml?branch=main&label=ci)](https://github.com/sente-os/resonant_grand/actions/workflows/ci.yml)
[![release](https://img.shields.io/github/v/release/sente-os/resonant_grand?label=release)](https://github.com/sente-os/resonant_grand/releases)
[![licence](https://img.shields.io/badge/licence-MIT-blue)](LICENSE)
![For Haiku](https://img.shields.io/badge/for-Haiku-f2cb5c)

<p align="center"><img src="https://raw.githubusercontent.com/sente-os/packages/main/registry/resonant_grand/screenshot-1.png" width="820" alt="Resonant Grand playing Clair de lune, with its keys pressed and the controls of its action"></p>

## Features

- **A piano of your own**: start from a preset such as Concert, Nocturne or Velvet, then soften the hammers, retune the strings or move to another room.
- **Play it or listen**: use a MIDI keyboard or the computer's own keys, or open one of the classical pieces that come with it.
- **Keep what you played**: record it, and save it as a MIDI file or as sound to share.

Working out every note keeps the processor busy, so an older computer may
struggle.

<p align="center"><img src="https://raw.githubusercontent.com/sente-os/packages/main/registry/resonant_grand/screenshot-2.png" width="820" alt="The same piece on the piano roll, its notes falling to the keys"></p>

<p align="center"><img src="https://raw.githubusercontent.com/sente-os/packages/main/registry/resonant_grand/screenshot-3.png" width="820" alt="The library of presets, each a piano of its own"></p>

## Install

On Haiku, 64-bit Intel or AMD:

```sh
pkgman add-repo https://pkg.getsente.io/haiku/x86_64
pkgman install resonant_grand
```

On [air/OS](https://airos.works), 64-bit ARM:

```sh
pkgman add-repo https://pkg.getsente.io/airos/arm64
pkgman install resonant_grand
```

## Contributing

See [AGENTS.md](AGENTS.md).

## Licence

Resonant Grand is Nefoxya's, under the MIT licence, and our changes to it,
`package/haiku.patch` and `package/files/`, are under the same. The rest of
this repository is Sente's, under MIT too: see [LICENSE](LICENSE). The pieces in
`package/music/` are Bernd Krueger's, from
[piano-midi.de](http://www.piano-midi.de), under
[CC BY-SA 3.0 DE](package/music/LICENSE).
