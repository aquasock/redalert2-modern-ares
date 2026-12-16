# Engine extensions (Yuri's Revenge)

Some mods need an engine extension, for example Ares. Such an extension isn't part of this
repository: it lives in its own folder or repository, under its own licence. You build it in
yourself.

## Building with one

```sh
./build.sh mac-one -DRA2_YR_EXTENSION=/path/to/extension
```

For Ares ([ra2yr-ares](https://github.com/lastowl/ra2yr-ares), 4-clause BSD), clone it next to
this repository and use the shorthand:

```sh
./build.sh mac-one -DRA2_WITH_ARES=ON       # uses ../ra2yr-ares
```

Builds that include a 4-clause BSD extension are for your own use. Its licence and this project's
GPL-3.0 don't allow distributing them combined.

## What an extension provides

The folder has an `extension.cmake`, which `yr/yr.cmake` includes with `RA2_EXT_DIR` set to the
folder. It sets:

| Variable | Meaning |
|---|---|
| `RA2_EXT_FIXUPS` | A fixups JSON file. Its rows are applied to the decompiled units after `yr/fixups.json` (`yr/tools/yr_units.py --extra-fixups`). `append` rows read from the `glue/` folder next to it. |
| `RA2_EXT_APPENDS` | Those glue files, so the build reruns when they change |
| `RA2_EXT_SOURCES` | `.cpp` files compiled with the Yuri's Revenge units' dialect and headers |
| `RA2_EXT_INCLUDE_DIRS` | Extra include folders for those units |
| `RA2_EXT_DEFINITIONS` | Definitions for the units and the host (Ares sets `RA2_HAVE_ARES=1`, which makes the Mod settings page (Options > Enhancements > Mod) offer its Ares row) |

Without an extension, the game builds exactly as before.
