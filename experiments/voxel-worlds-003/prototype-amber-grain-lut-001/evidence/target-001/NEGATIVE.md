# Retained optimized callback name

This first probe compiled all four real classic ESP32 O3 objects, then failed
its symbol assertion because it required a separately named `projectRange`.
The compiler inlined that method into the retained `projectColumns` callback.
The native comparisons had already passed. No device fault or performance
failure was observed, and no port or install was involved.

The corrected probe checks the actual optimized callback together with
`updateBatch`, `renderSpan` and the public factory; it retains full object
disassembly and compiler stack metadata. It does not disable inlining to obtain
a convenient symbol. This failed checkpoint is preserved. See target-002 and
the final qualification receipts for the passing probe; do not treat this
directory as a complete qualification receipt.
