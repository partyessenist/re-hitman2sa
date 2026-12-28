# Rijndael constant tables

The fifteen arrays are from [nfdump v1.6.22, bin/rijndael.c](https://github.com/phaag/nfdump/blob/v1.6.22/bin/rijndael.c#L122-L1034).
The upstream file has SHA-256
`0be9d7426325a472976f359b36f14c3ded6cb7242aad2f3473e181df5a1202ec`.
The [original notices](NOTICE.txt) credit Szymon Stefanek's 2000
implementation based on version 2.4 of the reference code. Retain the
notices with distributions.

Only the table initializers were imported. Values were read from the C
source and formatted as hex, retaining array order, element widths and
dimensions. The VC6 adaptation uses externally linked read-only arrays
in a namespace. Internal constants without users disappear at compile
time. The namespace, linkage and file name are provisional.

All fifteen arrays match the Windows image in sequence. Neither the
original supplier nor a consumer of these tables has been established.
No routines or additional game behavior are inferred from the match.
