# Offline package superseded before hardware use

Candidate001 admitted the correct new-MAC manifest and app bytes, but retained
an old-board README command in its nested package. Peer review caught this
operator documentation defect. No hardware run used candidate001.

Use candidate002 and its scoped installer instead. It preserves the old README
as explicit historical lineage outside the nested package and supplies a
current new-board guide. Original candidate001 bytes remain for audit.
