# Mainline reconciliation — PR #29

Source parent: b159a57c4d4a6c4b32106a41fd43837ac8e6e559
Mainline parent: 5048b2627eee1afc124f7cd39f17bcfd0bd6b93f

Mainline gained 41 paths since the common ancestor. 21 source/header/test/tool paths were byte-identical to the Stormglass branch. Twelve paths differed: the qualification workflow and CMake preserve additional experimental/batch/trace test gates; common.h and population.cpp retain explicitly gated Stormglass/Amber entries and otherwise preserve the same donor ordering and metadata; eight imported scene implementations preserve their single-step semantics while splitting simulation advancement from final projection for batch updates. Eight donor experiment documentation directories were absent and are restored byte-for-byte from mainline. No default physical admission, flash or release is implied. Historical measured results retain their original source identities.

Exact-head hosted CI is required before software merge. The reconciled tree preserves the prior experimental work rather than substituting stale copies or dropping evidence.
