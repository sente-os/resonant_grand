# ports

Others' apps, brought to [Haiku](https://www.haiku-os.org) and
[air/OS](https://airos.works) by Sente. Each stays its author's, with their
name, design and licence; what is here is only what makes it run there.

| Port | What it is | Its author |
|---|---|---|
| `resonant_grand` | [Resonant Grand](https://github.com/cyrcule/ResonantGand), a concert grand computed as it is played | Nefoxya |

A port is a folder of `package/ports/`:

| File | Is |
|---|---|
| `source` | the author's source, by address and SHA-256, and what else the build needs |
| `haiku.patch` | our changes to the author's files |
| `files/` | the files we add to them |
| `build.sh` | its recipe: version, description, licence and build |
| `*.rdef`, `pictures/` | its signature, file types and icon |
| `music/` | what of others' comes with it, with its own licence: Resonant Grand's pieces, from [piano-midi.de](http://www.piano-midi.de) |

```sh
scripts/build.sh resonant_grand airos-arm64    # a package, in out/airos-arm64/packages
scripts/build.sh resonant_grand haiku-x86_64
scripts/edit.sh open resonant_grand            # its source as one tree, in out/edit/
scripts/edit.sh save resonant_grand            # that tree's changes, back to the port
```

Building needs Podman and a checkout of
[sente-os/packages](https://github.com/sente-os/packages), `../packages` or
`PACKAGES`.

Our own work here is under the MIT licence, in `LICENSE`. A port's patch and
added files are under its author's licence, and Resonant Grand's music is Bernd
Krueger's, under CC BY-SA 3.0 DE.
