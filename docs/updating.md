# Moving to a newer Chromium

1. Write the new version into `CHROMIUM_VERSION`. The current stable versions
   are on [Chromium Dash](https://chromiumdash.appspot.com/releases?platform=Mac).
2. Get it and apply the changes:

       tools/fetch.py build/src-new --target-cpu x64
       tools/apply.py build/src-new

   `apply.py` first tries all patches on copies. If one does not fit, it names
   it and leaves the source as it was.
3. If patches do not fit, repair them as described below.
4. Build, and go through the checks at the end of the feature documents.

`fetch.py` reads the versions of compilers and tools from Chromium itself, so
nothing else needs to be changed.

## Repairing a patch

The patches are managed with [quilt](https://savannah.nongnu.org/projects/quilt)
(`brew install quilt`). Work in an unpatched source tree that has the files
from `src/` copied into it.

    export LITHIUM=/path/to/lithium
    alias q='quilt --quiltrc "$LITHIUM/tools/quiltrc"'
    q push -a          # applies patches until one fails
    q push -f          # applies the part of it that fits; the rest is in *.rej
    # edit the files to make the change that is in the .rej files
    q refresh          # writes the repaired patch
    q push -a          # goes on with the others

To change something that belongs to an existing patch, edit the file and run
`q refresh <patch>`. To patch another file, run `q add <file>` before editing.

## Updating the container engine

`src/brave` has the same paths as
[brave-core](https://github.com/brave/brave-core). The changes made for Lithium
are listed in [containers.md](containers.md). Brave moves to new Chromium
versions quickly, so if `src/brave` no longer compiles, their repository
usually shows how to fix it.
