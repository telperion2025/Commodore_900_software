# FreeGEM AES 3.0: upstream import

Source: OpenGEM 7 RC3 SDK, `GEM AES AND SOURCE CODE/FreeGEM AES 3.0 (source code)`,
from https://github.com/shanecoughlan/OpenGEM (9/04/2000 build by John Elliott).
Licence: GNU GPL v2 (`license.txt`); Caldera Thin Clients released the GEM
sources under the GPL in 1999.

The first commit of this directory is the upstream tree unchanged except
for mechanical normalisation, so later commits show the C900 port as diffs:

- file names lower-cased (Coherent is case-sensitive and the sources
  `#include "aes.h"` etc. in lower case),
- CR/LF line endings and DOS end-of-file (Ctrl-Z) bytes removed,
- `SETTINGS.ZIP` and `GETLDIV.BAT` (Pacific C / DOS build helpers) left out.
