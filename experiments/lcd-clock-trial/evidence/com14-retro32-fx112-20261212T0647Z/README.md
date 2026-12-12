# COM14 Retro32 #112: Aqua Interference

Matched CORE0, native 320×240 RGB565, 16-row stream/PIPE1; 120 measured intervals per clock. At 40→80→40 MHz, median intervals were 30,766→15,405→30,766 µs, p95 30,773→15,409→30,773 µs. Same frame-17 oracle `ec1b24bf` across all three. Reused qualification without a probe. Restored 40 MHz with lease off. The 80 MHz p95 is 49 µs above nominal wire floor, so no dual-core repeat warranted. This measures firmware presents, not optical refresh. Next unmatched effect: #113.
