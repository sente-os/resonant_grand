# Resonant Grand

**A concert grand piano for [Haiku](https://www.haiku-os.org).**

Resonant Grand computes its sound as it is played, with no recorded samples. It is
[Nefoxya's app](https://github.com/cyrcule/ResonantGand), brought to Haiku by Sente.

[![ci](https://img.shields.io/github/actions/workflow/status/sente-os/resonant_grand/ci.yml?branch=main&label=ci)](https://github.com/sente-os/resonant_grand/actions/workflows/ci.yml)
[![release](https://img.shields.io/github/v/release/sente-os/resonant_grand?label=release)](https://github.com/sente-os/resonant_grand/releases)
[![licence](https://img.shields.io/badge/licence-MIT-blue)](LICENSE)
![For Haiku](https://img.shields.io/badge/for-Haiku-f2cb5c)

<p align="center"><img src="https://raw.githubusercontent.com/sente-os/packages/main/registry/resonant_grand/screenshot-1.png" width="820" alt="Resonant Grand playing Clair de lune, with its keys pressed and the controls of its action"></p>

## Features

- **No samples**: strings, hammers, soundboard and room are computed for each note.
- **Yours to build**: choose a preset, or make a piano of your own in the Workshop.
- **MIDI**: play from a MIDI keyboard or the computer's, and open, record and save MIDI files.
- **Music to begin with**: thirty classical pieces come with it.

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
