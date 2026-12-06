# Git publication attributes correction

The root staged-byte audit rejected Git newline conversion before publication.
This specimen's own `*.json text eol=lf` rules overrode the parent archive rule,
which would have changed six frozen CRLF JSON files. No altered evidence was
committed. The correction appends `* -text` to this metadata file only.

[The original 120-byte attributes](evidence/publication-attributes001/original-gitattributes)
and [old/new hash receipt](evidence/publication-attributes001/receipt.json) are
retained. Original provenance001 remains unchanged: reconstruct its one old
attributes entry using the archived bytes; all other 123 listed files remain
byte-identical. Candidate code, headers, generators, target objects and receipts
are unchanged. No native or target retest is implied by this publication fix.
