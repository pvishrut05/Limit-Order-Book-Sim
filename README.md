# LOBSim: Limit Order Book Reconstruction Engine

A C++20 engine that replays historical Nasdaq market data message by message and rebuilds the full limit order book at every event. The book is validated against an independent reference (LOBSTER) at each step. This is the first layer of a larger project: a backtesting engine with realistic fill simulation (queue position, latency, adverse selection) on top of a provably correct book.

Current state: the reconstruction engine is complete and validated against LOBSTER to the extent the LOBSTER sample data allows. That extent turned out to be bounded, for reasons described below. The next phase replaces the CSV front-end with a raw Nasdaq ITCH 5.0 binary parser, which removes the bound.

## Results

Results from tag `v0.1-lobster`. INTC, 2012-06-21, 09:30:00 to 16:00:00, LOBSTER level-10 sample.

| Metric | Value |
|---|---|
| Messages processed | 624,040 |
| Events replayed (after seed) | 624,038 |
| Replay time, book only | 172 ms |
| Throughput, book only | ~3.6M events/sec, single thread |
| Load time (two CSVs, ~29M fields) | 1,441 ms |
| Distinct order IDs added | 304,790 |
| Price range | $26.52 to $27.68 |
| Divergences from reference | 118 (price, side) pairs, all traced to the dataset, none to engine defects |
| Unit tests | all passing (doctest) |

Hardware and compiler for the throughput number: Apple M5 Max, Apple clang 21.0.0 (arm64-apple-darwin25.6.0), macOS 26.6.2, release flags `-O2 -g`. Throughput is measured with `--no-diff`, so it covers message dispatch and book mutation only, not the reference comparison.

Message type distribution for the day:

| LOBSTER type | Meaning | Count | Share |
|---|---|---|---|
| 1 | New limit order | 304,790 | 48.84% |
| 2 | Partial cancel | 8,028 | 1.29% |
| 3 | Full delete | 278,739 | 44.67% |
| 4 | Visible execution | 28,924 | 4.63% |
| 5 | Hidden execution | 3,559 | 0.57% |
| 6 | Cross / auction | 0 | 0.00% |
| 7 | Trading halt | 0 | 0.00% |

Cancels and deletes outnumber executions by 9.9 to 1. Most orders that enter this book leave it without trading.

## The validation problem

The original plan was simple: replay LOBSTER's message file, rebuild the book, and assert that the top 5 levels match LOBSTER's orderbook file at every one of the ~624k events. That claim is not achievable from a level-10 LOBSTER file, and the reason is worth understanding because it is a property of the data, not the code.

### What LOBSTER's message file contains

LOBSTER reconstructs the full book from the raw Nasdaq ITCH feed, then exports two CSVs for a requested number of levels (here 10). The orderbook file holds the top-N levels after every event. The message file holds the events that caused those changes.

The message file only contains events whose price falls inside the top-N levels at the time of the event. An order resting 30 levels deep never appears when it is added. If the market later moves toward that price and it enters the top 10, the order's depth shows up in the orderbook file, but there is no message that put it there. If that order is then cancelled while still visible, the cancel does appear.

### Why the seed does not fix it

The sample window starts at 09:30:00, but the book already contains thousands of shares from pre-market orders whose Add messages are not in the window. The engine handles this by seeding: it reads reference row 1 and populates each visible price level with the correct aggregate size, then replays from message 2 onward.

The seed gives 10 levels of depth on each side. On a penny-spread, tick-constrained stock like INTC, 10 levels is about 10 cents of price coverage. On 2012-06-21 the seed band was $27.42 to $27.51 on the bid side and $27.52 to $27.61 on the ask side. INTC ranged from $26.52 to $27.68 that day, about 116 ticks. Every tick the price moved past the edge of the seed band brought in depth whose Adds were never in the message stream.

The contamination is fixed in price space, not rank space. It sits at prices the engine has never seen an Add for, and it becomes visible to a top-5 comparison when the levels above it drain. From seed row 1, a contaminated price first reached level 5 at event 647. From seed row 10,000, at event 10,639. In both cases roughly 640 events, which is about how long it takes the market to eat through five levels of INTC depth.

### What this means for the claim

Exact top-5 match across a full trading day cannot be produced from a level-10 LOBSTER file by any implementation. The information is not in the file.

What can be claimed, and what this project claims: every divergence between the engine's book and the reference has been audited and attributed to this artifact. None is attributable to a defect in the engine. Details in the audit section below.

The fix is to reconstruct from the full ITCH feed starting at the beginning of the trading day. There is no window and no seed; every Add is present. See Roadmap.

## Divergence audit
## IMPORTANT

With seed row 1 and strict top-5 comparison, 118 distinct (price, side) pairs diverged from the reference at some point during the day. Each was classified by where it sat relative to the seed band and by the sign of the delta (engine size minus reference size).

**Class 1: outside the seed band, engine has zero.** About 90 of the 118. Prices below $27.42 on the bid and above $27.61 on the ask. The engine never saw an Add at these prices because they were outside LOBSTER's window when the orders arrived. Not recoverable from this file.

**Class 2: inside the seed band, positive delta.** A removal (cancel, delete, or execution) arrived for an order ID the engine had never seen, at a price where the engine's anonymous seeded depth was already exhausted. The engine refused to take the level negative. It is overstated by exactly the amount it refused. Correct behavior producing a wrong number.

**Class 3: inside the seed band, negative delta.** Eight rows. These were the only candidates for an engine bug, since inside the seed band the engine started with correct depth and clamping can only make it too high.

| Side | Price | First divergence (event) | Delta |
|---|---|---|---|
| ASK | $27.57 | 742 | -100 |
| ASK | $27.59 | 680 | -400 |
| ASK | $27.60 | 682 | -1,000 |
| BID | $27.42 | 371 | -100 |
| BID | $27.43 | 10,460 | -900 |
| BID | $27.44 | 10,382 | -2,900 |
| BID | $27.45 | 6,367 | -500 |
| BID | $27.46 | 9,396 | -100 |

Each was traced by logging every removal at that price and side: order ID, whether the ID was known, size removed, resulting total, and remaining anonymous depth. In all eight, anonymous removals only consumed anonymous seeded depth, and the anonymous pool never went negative. The arithmetic balanced.

The mechanism is the window sliding sideways. A price inside the seed band can drop out of LOBSTER's visible top 10 when the market moves away from it. An order added at that price during the gap generates no message. When the market returns and the order is cancelled, the cancel appears. The engine sees a removal with no matching Add, has legitimate seeded depth to take it from, and ends up short by that order's size. No clamp fires because nothing went negative.

## Data

LOBSTER free sample files: https://lobsterdata.com/info/DataSamples.php

Download `LOBSTER_SampleFile_INTC_2012-06-21_10.zip` and extract into `data/`:

```
data/INTC_2012-06-21_34200000_57600000_message_10.csv
data/INTC_2012-06-21_34200000_57600000_orderbook_10.csv
```

The numbers in the filename are milliseconds after midnight: 34200000 is 09:30:00, 57600000 is 16:00:00. The `data/` directory is gitignored.

Raw ITCH sample files come from Nasdaq's public server at https://emi.nasdaq.com/ITCH/ and go in `data/itch/`:

```bash
curl -f -C - -O "https://emi.nasdaq.com/ITCH/Nasdaq%20PSX%20ITCH/20190327.PSX_ITCH_50.gz"
```

816,988,479 bytes compressed, 1,846,164,990 decompressed. Nasdaq has pruned the `.md5sum` sidecars for the older dates, so integrity is verified with gzip's own trailer instead, which covers truncation and any corrupted byte:

```bash
gunzip -t 20190327.PSX_ITCH_50.gz && echo OK
gunzip -k 20190327.PSX_ITCH_50.gz
```

Always pass `-f` to curl. Without it a 404 is written to disk under the requested filename, and an HTML error page named `.gz` fails in confusing ways later.

INTC was chosen over AAPL because in 2012 INTC was a low-priced, tick-constrained stock with a one-cent spread and deep queues at every level, which is the regime where queue-position effects matter. That same property is what makes 10 levels a narrow price band, and is the reason the validation problem above shows up within seconds.

### LOBSTER format notes

Message file, 6 columns: Time, Type, OrderID, Size, Price, Direction.

- Time is seconds after midnight with fractional nanoseconds. The reader parses it as two integers and combines them; it never goes through `double`.
- Price is in units of 1/10000 dollar. 265200 is $26.52. The engine stores this raw value unchanged in a field named `price_e4`; there is no tick conversion and no divisibility assertion. ITCH prices carry the same unit, so the ITCH front-end feeds the book without converting.
- Direction is 1 for the bid side, -1 for the ask side. On an execution (type 4 or 5), Direction refers to the side of the resting order that was hit, not the aggressor. A type-4 with Direction -1 means a resting sell was executed, so a buyer crossed the spread.
- Type 2 (partial cancel): Size is the amount removed, not the new remaining size.
- Types 5, 6, 7 do not change visible depth and are handled as explicit no-ops.

Orderbook file, 40 columns for level 10: ask price 1, ask size 1, bid price 1, bid size 1, ask price 2, and so on. Row k of the orderbook file is the book state after message k. Unoccupied levels are padded with a large sentinel price and size 0; the reader treats these as "no level," never as a price.

## ITCH front-end (MP1)

The LOBSTER path is bounded by the dataset's visible-price window. Removing that bound means reading the feed LOBSTER itself reads: Nasdaq TotalView-ITCH 5.0, in BinaryFILE format, where every message is a 2-byte big-endian length prefix followed by that many bytes of message. The first byte of each message is an ASCII type code and the next ten are a header every type shares.

MP1 is framing with no field decoding: walk the whole file by length prefix, decode the 11-byte header only, count everything, and land exactly on end of file. One mis-framed message desynchronizes every message after it, so the file must be consumed to the byte before anything downstream can be trusted.

### What is built

| Component | Responsibility |
|---|---|
| `be.h` | `be16`, `be32`, `be48`, `be64`. Byte-indexed shifts rather than pointer casts, so there is no alignment or strict-aliasing issue and nothing to sign-extend. `be48` is separate because six bytes cannot be `memcpy`'d into a `uint64_t` and byteswapped. |
| `ItchLengths.h` | Message length per type byte, indexed by the raw byte. A zero entry means "no length on record", in which case the prefix is authoritative. Also carries the framing bounds. |
| `ItchMessage` | What framing knows without a type-specific decoder: type, locate, timestamp, message pointer, length, file offset. The pointer is a borrowed view into the reader's buffer, valid only until the next `next()`. |
| `ItchReader` | Buffered pull iterator. Owns a fixed window, refills by moving the unconsumed tail to the front and reading in behind it, and reports one of six terminations. |
| `ItchScan` | Drives the reader and fills `ScanStats`: per-type histogram, message and byte totals, first and last timestamp, timestamp regressions, length mismatches, unlisted types, and the system-event sequence. |
| `ItchSplitter` | Writes a single symbol's messages back out in the same BinaryFILE format, keeping every `S` and `R` so the result is self-describing. |
| `ItchLocates` | Builds locate to symbol from the `R` block. |

### Design notes

**The window removes split-message handling entirely.** A naive buffered reader has to cope with a length prefix or a body straddling a refill. Because ITCH messages have a known small maximum, the reader instead guarantees that a prefix plus the longest possible message is always resident, which means one refill per message is sufficient and no pointer can be invalidated mid-message. `available()` is therefore called exactly once per message, before the message pointer is taken.

**Three kinds of ending, not two.** `CleanEOF` means the cursor landed exactly on a message boundary. `TrailingBytes` means fewer than two bytes remained where a prefix should be. `TruncatedBody` means a prefix was read and the file ended before its body. They indicate different faults, so they are distinguished rather than collapsed into a boolean.

**Two framing checks that do not depend on each other.** A length prefix outside the plausible range stops the walk, because a desynchronized reader reads a body byte as a length and almost always gets something large, which fires within a few messages of the actual desync. Separately, ITCH timestamps are written in event order, so a count of timestamp regressions catches a desync even when every length happens to look plausible. A clean file reports zero of both.

**A length that disagrees with the table is counted, not fatal.** The table could be wrong for a type the engine does not decode, so the prefix stays authoritative for advancing and the disagreement is recorded. This becomes a hard failure in MP3, once every offset has been verified against the specification.

**The reader does not know the book exists.** `ItchReader` returns data; `main` drives the loop. The scan, the locate map and the splitter all run with no `OrderBook` in existence, and `apply()` stays the single seam that lets the LOBSTER and ITCH front-ends feed the same engine.

### Reference reconstruction

MP4 diffs against an independent reconstructor rather than against LOBSTER. Two candidates were evaluated by running both on synthetic ITCH input.

`meatpy` was rejected. It truncates timestamps to microseconds, which breaks a join key on a nanosecond feed where two messages routinely share a microsecond. It emits prices as dollars in a float. Its recorder snapshots the book *before* applying each event while stamping the row with that event's timestamp, so every row is the state after the previous message. And it emits no row at all for non-displayable trades.

`martinobdl/ITCH` was chosen. It writes a message file and a book file keyed on the same event, keeps timestamps as integer nanoseconds, records state *after* the event, and emits a message row for `P` while correctly leaving the book unchanged. It needs `#include <cstdint>` added to `include/utility.hpp` to compile on a current toolchain, and its output carries prices as doubles in dollars at six significant digits, which loses a digit on sub-penny prices above $100; both are patched before use.

The reference is patched for output format only and frozen before the first diff. Any later change to its reconstruction logic must be justified from the specification, decided before seeing which way it moves the comparison. A reference edited to agree with the engine is a mirror, and a clean diff against a mirror proves nothing.

### Symbol isolation (MP2)

Every message carries a 2-byte locate code and nothing else identifies the instrument. `A`, `F`, `P` and `Q` also carry a redundant 8-byte symbol, but `X`, `D`, `E`, `C` and `U` carry neither — on a busy name those are the overwhelming majority. So filtering by symbol string is impossible, and the Stock Directory (`R`) block has to be read first to learn which locate to keep. That ordering is what makes this two passes rather than one.

`buildLocateMap` runs on `ItchReader` like everything else and stops at the first order-book message, since the directory block sits entirely at the front of the file. The break is verified once by running with `--full-directory` and confirming the entry count is unchanged; after that it is assumed.

`split_by_locate` writes the matching messages back out in the same BinaryFILE format, keeping every `S` and `R` regardless of locate so the result is self-describing: the split file carries its own directory and its own replay phases, and the parser needs no second code path to read it.

The strongest check available costs nothing: scan the output with the same `itchScan` used on the raw file. Any error in the writer surfaces as a non-`CleanEOF` termination, and the per-symbol histogram falls out of the same run.

### Results, INTC on PSX 2019-03-27

Raw venue file: 1,846,164,990 bytes consumed to exactly end of file, `CleanEOF`, zero length mismatches, zero timestamp regressions, six system events in the order `O S Q M E C`.

Directory: 8,712 entries, no locate announced twice. INTC resolves to locate **4135**.

Split file: 6,076,739 bytes, 200,889 messages, re-read to `CleanEOF` with message and byte counts matching the splitter's own. 304x smaller than the venue file, which is what makes every later milestone cheap to iterate on.

| Type | Meaning | Count | Share |
|---|---|---|---|
| `A` | Add Order | 88,912 | 44.26% |
| `D` | Order Delete | 87,880 | 43.75% |
| `R` | Stock Directory | 8,712 | 4.34% |
| `U` | Order Replace | 8,073 | 4.02% |
| `X` | Order Cancel | 5,673 | 2.82% |
| `E` | Order Executed | 1,546 | 0.77% |
| `P` | Trade, non-displayable | 61 | 0.03% |
| `C` | Executed with Price | 13 | 0.01% |
| `F` | Add with MPID | 9 | 0.00% |
| `S` | System Event | 6 | 0.00% |
| `L` | Market Participant Position | 2 | 0.00% |
| `H` | Stock Trading Action | 1 | 0.00% |
| `Y` | Reg SHO Restriction | 1 | 0.00% |

First timestamp 03:06:16.494868626, last 17:05:00.000007495 — the feed runs for hours either side of the 09:30 to 16:00 session.

Four things in that distribution matter for what comes next.

**Replace is 4% of the feed.** 8,073 `U` messages. The LOBSTER path never emitted one, because LOBSTER decomposes exchange-level replaces before export. This is the first data the engine has seen that exercises `OrderBook::Replace` at all, and the reason it had to be native rather than decomposed in the parser.

**Cancels and deletes outnumber executions 60 to 1.** `(D + X) / (E + C)` = 93,553 / 1,559. The same ratio on LOBSTER's Nasdaq-sourced INTC day in 2012 was 9.9 to 1. PSX is a far thinner venue and the resting population turns over almost entirely without trading.

**Adds and deletes are nearly equal** — 88,921 against 87,880 — which says the same thing from the other direction.

**There are exactly 13 `C` messages.** Executed-with-price is the case where the shares leave at the order's display price while the message carries the tape price, and it is the likeliest place for two independent reconstructors to disagree. Thirteen is few enough to decode and adjudicate every one by hand during MP4.

### Full decode (MP3)

Framing finds every message; decode reads the bodies. `decodeItch` takes an `ItchMessage` and produces a `NormalizedMessage`, returning false for the types that have no book effect at all (`S`, `R`, `B` and everything skipped by length). After this the ITCH path reaches the same `apply()` and `OrderBook` the LOBSTER path has been feeding since the start.

Mechanically it is the simplest milestone: fields at fixed offsets, read with helpers that were already tested. What makes it substantive is that it forces four decisions LOBSTER's exporter had already made on the engine's behalf.

**Price and side are absent on `X`, `D` and `E`.** Those messages carry a reference and a quantity and nothing else — the exchange already sent the price and side on the `A`, and expects the consumer to have kept them. The tempting fix is a reference-to-attributes map in the decoder, which is the same duplicate map the replace correction rejected: `OrderBook::orders_` already holds exactly those facts under exactly that key, and a second copy has to replicate the whole order lifecycle to stay consistent. The removal messages' price and side are not missing information to recover, they are redundant by construction. So `NormalizedMessage` carries `PRICE_ABSENT` (`INT64_MIN`) and `SIDE_ABSENT` (`0`), and the book's price- and side-agreement assertions became conditional on the value being present. The book reads its own record either way.

**The unknown-reference fallback is off on this path.** On the LOBSTER path a removal can legitimately reference an order whose add fell outside the visible window, and the only recourse is to trust the message's price and side — that branch is where the 118 divergences come from. On ITCH, replaying from the `O` message with the complete feed, every `E C X D U` references an order whose add was processed. A miss is a bug in framing, decode or the book, never in the data. `OrderBook` now defaults to strict and the LOBSTER path opts into tolerance, so forgetting the flag fails loudly rather than silently producing a wrong book. The fallback also *requires* price and side, which this path does not have, so the two decisions are one decision.

**`size` widened to `uint64_t`.** `Q` carries shares in eight bytes, the only such field in the protocol. The better argument is consistency: `RestingOrder::size` and `Level::size` were already 64-bit while the `OrderBook` entry points took `uint32_t`, so there was an implicit narrowing at the `apply()` boundary. Widening removed it rather than adding one.

**Trading state is encoded in `price` on a type 7**, following LOBSTER: `-1` halted, `0` quotation only, `1` trading, with `-2` added for ITCH's paused state, which LOBSTER does not distinguish. `PRICE_ABSENT` is `INT64_MIN` precisely so that `-1` stays available here.

### The reconciliation checks itself

MP3's gate needs no recorded expectations. The raw type histogram and the normalized histogram are collected on the same walk, so the mapping is verified against itself, per type: `byNormType[1]` must equal `byType['A'] + byType['F']`, `byNormType[4]` must equal `byType['E'] + byType['C']`, and so on. A type routed to the wrong number makes exactly two rows disagree and the report names them. The totals must also sum to the message count, which catches anything dropped or double-counted.

This is what caught the first version of the decoder, which assigned the ASCII type byte to `nm.type` instead of the normalized 1-8 value. `apply()` switches on that field, so every message would have been a silent no-op.

### Results, full PSX venue file 2019-03-27

61,784,530 messages, 1,846,164,990 bytes consumed to exactly end of file, across 8,712 symbols.

| Type | Count | Share | | Normalized | Count |
|---|---|---|---|---|---|
| `A` Add Order | 27,591,807 | 44.66% | | 1 new limit order | 27,638,749 |
| `D` Order Delete | 27,444,302 | 44.42% | | 2 partial cancel | 2,280,948 |
| `U` Order Replace | 4,077,177 | 6.60% | | 3 full delete | 27,444,302 |
| `X` Order Cancel | 2,280,948 | 3.69% | | 4 visible execution | 291,881 |
| `E` Order Executed | 286,859 | 0.46% | | 5 hidden execution | 19,192 |
| `F` Add with MPID | 46,942 | 0.08% | | 6 cross | 0 |
| `P` Non-displayable | 19,192 | 0.03% | | 7 trading action | 8,777 |
| `Y` Reg SHO | 8,853 | 0.01% | | 8 replace | 4,077,177 |
| `H` Trading Action | 8,777 | 0.01% | | no normalized message | 23,504 |
| `R` Stock Directory | 8,712 | 0.01% | | **total** | **61,784,530** |
| `L` MPID Position | 5,932 | 0.01% | | | |
| `C` Executed w/ Price | 5,022 | 0.01% | | | |
| `S` System Event | 6 | 0.00% | | | |
| `V` MWCB Decline Level | 1 | 0.00% | | | |

Every normalized row agreed with its raw counterpart. System events: `O` 03:06:16, `S` 08:00:00, `Q` 09:30:00, `M` 16:00:00, `E` 17:00:00, `C` 17:05:00.

**The assertions were live for that run.** The release build is `-O2 -g` with no `-DNDEBUG`, so `decodeItch`'s length-table check ran against all 61.8M messages and its buy/sell-indicator check against all 27,638,749 adds, neither firing. The same file was then replayed under AddressSanitizer and UndefinedBehaviorSanitizer with identical counts and no diagnostics, which is the first time the reader's refill arithmetic and the unaligned reads in `be48` have been exercised at that scale.

Four observations from the distribution:

**PSX ran no crosses at all.** Zero `Q` messages venue-wide, not merely for INTC. The cross decoder will never be exercised by this dataset or any PSX day, so its fixture test is the only check it will ever have.

**Replace is 6.6% of the venue feed** — over four million messages the LOBSTER path never produced, since LOBSTER decomposes replaces before export.

**8,777 `H` messages against 8,712 symbols,** roughly one each. So the trading-state machine gets real exercise venue-wide, unlike the single `H` in the INTC split file — and it confirms the state has to be keyed by locate rather than held globally.

**Cancels and deletes outrun executions 102 to 1**, from `(27,444,302 + 2,280,948) / (286,859 + 5,022)`. INTC alone on this venue was 60 to 1; LOBSTER's Nasdaq-sourced INTC day in 2012 was 9.9 to 1.

## Building

Requires CMake 3.20+ and a C++20 compiler. On macOS, `xcode-select --install` provides clang, lldb, and make.

Two out-of-source build directories, because the build type is baked in at configure time:

```bash
# Debug: no optimization, full debug info, AddressSanitizer + UndefinedBehaviorSanitizer
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug -j

# Release: optimized, debug info retained for stack traces
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j
```

Rerun the `cmake -S` step only when `CMakeLists.txt` changes or a source file is added.

### Compiler flags

| Build | Flags | Purpose |
|---|---|---|
| Debug | `-g -O0 -fsanitize=address,undefined -Wall -Wextra` | Correctness. Sanitizers report memory errors and undefined behavior at the moment they happen, with a stack trace. Roughly 2x slower and 3x more memory than an unsanitized build. |
| Release | `-O2 -g -Wall -Wextra` | Measurement. All throughput numbers come from this build. `-g` is retained so crashes in the optimized build still produce readable stack traces. |

Flag by flag:

- `-g`: emit debug info (source line mapping, symbol names). No runtime cost.
- `-O0`: no optimization. Code matches source line for line, so single-stepping works and no variable is optimized away. Also 10x to 50x slower on tight loops. Never benchmark this build.
- `-O2`: standard optimization level. Inlining, loop transforms, register allocation.
- `-Wall -Wextra`: two curated warning sets. Signed/unsigned comparison warnings are treated as bugs, not noise.
- `-fsanitize=address`: heap and stack buffer overflow, use-after-free, double-free, use-after-return. Leak detection is not available on macOS.
- `-fsanitize=undefined`: signed overflow, misaligned access, out-of-range shifts, invalid enum values, null dereference. Directly relevant for the upcoming binary ITCH parser, where unaligned reads from a byte buffer are undefined behavior.

The sanitizer flags are applied to both the compiler and the linker in the debug build.

## Running

```bash
./build/release/replay \
  --messages data/INTC_2012-06-21_34200000_57600000_message_10.csv \
  --book     data/INTC_2012-06-21_34200000_57600000_orderbook_10.csv \
  --seed 1 --levels 5
```

### Flags

| Flag | Argument | Default | Meaning |
|---|---|---|---|
| `--messages` | path | required | LOBSTER message CSV |
| `--book` | path | required | LOBSTER orderbook CSV |
| `--seed` | row index | 1 | Reference orderbook row to seed the book from before replay begins. Replay starts at the next message. |
| `--levels` | N | 5 | Number of levels per side to compare against the reference. Levels beyond the top 5 are known to diverge (see the validation problem). |
| `--limit` | N | none | Stop after N messages. Used with `--seed` to isolate a window for debugging. |
| `--no-diff` | none | off | Skip the reference comparison. For timing runs only. Output states that no comparison was performed. |
| `--itch` | path | none | Scan a raw ITCH 5.0 BinaryFILE. Mutually exclusive with the LOBSTER flags; the program scans and exits. |
| `--symbol` | TICKER | none | With `--itch`, read the Stock Directory and resolve this symbol's locate. |
| `--split` | path | none | With `--symbol`, write the filtered single-symbol file, then scan it and cross-check against the splitter's own counts. |
| `--full-directory` | none | off | Walk the whole file for the directory pass instead of breaking at the first order-book message. Used once to verify the break loses nothing. |

Exit codes: 0 for a clean match over the compared range, 1 for a mismatch, 2 for a usage or file error.

### Output

The load summary prints message count, reference row count and whether they match, first and last timestamp, price range, distinct order IDs, and the message type histogram. Replay then either completes or stops at the first mismatch, printing:

- the event index, decoded message (type, order ID, side, price in dollars and ticks, size, time)
- the failing field (side, level, price or size), expected and actual
- the engine's top-N and the reference top-N side by side

Example mismatch output from a run seeded at row 10,000:

```
*** MISMATCH at event 10639 ***
  message   Delete  id 18746127  B  $27.49 (274900 ticks)  x400  @ 09:31:20
  field     BID PRICE level 5
  expected  274400
  actual    274300
                                 MINE   |                      REFERENCE
  lvl           ask      sz         bid      sz  |          ask      sz         bid      sz
    1         27.51    3365       27.48    1073  |        27.51    3365       27.48    1073
    2         27.52    1100       27.47     700  |        27.52    1100       27.47     700
    3         27.53    1700       27.46    1537  |        27.53    1700       27.46    1537
    4         27.54    2100       27.45    1500  |        27.54    2100       27.45    1500
    5         27.55    2765       27.43     500  |        27.55    2765       27.44    3900
```

This delete emptied the $27.49 level. Every bid level shifted up one rank, and $27.44, which the engine has no depth at, moved from level 6 into level 5. The divergence existed before this event; this event made it visible to a top-5 comparison. This is a class-1 divergence.

## Validation methodology

The reference (LOBSTER's orderbook file) was produced by a different team, from the raw exchange feed, with a different implementation. Agreement between two independent reconstructions is the strongest correctness evidence available without access to the exchange itself.

The engine compares after every event. Both the engine's book and the reference row are normalized into the same `TopOfBook` struct (prices in ticks, occupancy counts instead of sentinel values) before comparison. The diff checks occupancy first, then walks levels in rank order checking price then size, and reports the first field that differs. Reporting only the first difference is deliberate: a single missing level shifts everything below it, so one root cause produces many differing fields.

Before each diff, the engine's own `TopOfBook` is checked for internal sanity: bid prices strictly descending, ask prices strictly ascending, no occupied level with zero size, best bid below best ask. This separates "the book state is wrong" from "the book state is fine but the extraction is wrong."

Invariants asserted during replay:

- an order found by ID has the price the message says it does
- a level's total size is at least the amount being removed, before every subtraction
- a level that reaches zero size is erased, not left at zero
- the book is never crossed

Removals for unknown order IDs are expected (they reference pre-window depth) and are handled by decrementing the aggregate level directly, clamped at zero. They are counted; the count plateaus once the seeded depth has churned out.

## Architecture

```
LOBSTER CSV reader ──┐
                     ├──▶ NormalizedMessage ──▶ apply() ──▶ OrderBook ──▶ TopOfBook ──▶ BookDiff
ItchReader ─→ decode ┘                                                        ▲
                                                                              │
                                                    ReferenceBookReader ──────┘
```

`NormalizedMessage` is a flat struct (`uint64_t timestamp_ns`, type, `uint64_t order_id`, `uint64_t new_order_id`, `uint32_t size`, `int64_t price_e4`, `int8_t side`) and is the contract between every layer. `new_order_id` is populated only by type 8, replace. `apply()` is a free function taking one message; it does not know where the message came from, which is what lets the ITCH front-end drop in without touching the book.

The current `OrderBook` is deliberately the simple version:

```cpp
std::unordered_map<uint64_t, OrderRef> orders_;              // id -> side, price, size
std::map<int64_t, uint64_t, std::greater<int64_t>> bids_;    // price -> aggregate size
std::map<int64_t, uint64_t> asks_;
```

Two sorted maps holding aggregate size per price, one hash map so removals can find their order by ID. This was built first because it is easy to get right, and the validation harness was needed before any optimization. The performance rewrite (arena-allocated intrusive lists, tick-indexed flat price array) comes after the ITCH validation, so that the rewrite is measured against a correct baseline.

### Layout

```
CMakeLists.txt
include/            headers
include/ITCH/       be, ItchLengths, ItchMessage, ItchReader, ScanStats, ItchScan,
                    ItchLocates, ItchSplitter
src/                lobster_reader, reference_book, book_diff, order_book, main
src/ITCH/           ItchReader, ItchScan, ItchLocates, ItchSplitter
tests/              doctest cases (test_main.cpp holds the doctest main)
tests/ItchFixture.h synthetic ITCH message builders for tests
third_party/        doctest.h (vendored, single header, MIT)
data/               LOBSTER CSVs (gitignored)
docs/               notebook, decisions, benchmarks
build/              out-of-source builds (gitignored)
```

## Tests

```bash
cmake --build build/debug -j
./build/debug/test
```

Run under the debug build so the sanitizers are active. `./build/debug/tests -ltc` lists cases; `-tc="*pattern*"` runs a subset.

`tests/test_be.cpp`, `tests/test_itch_length.cpp`, `tests/test_itch_reader.cpp` and `tests/test_itch_splitter.cpp` cover the ITCH front-end; the rest cover the book and the diff.

Coverage includes: identical rows compare equal; size and price differences caught at the correct level and side; engine book thinner than reference (occupancy reported, no out-of-bounds read); reference thinner than engine; sanity checks reject crossed books, zero-size levels, and out-of-order prices; add/reduce/remove/execute against known and unknown IDs; a full delete emptying a level; a partial reduce leaving size behind.

## Known limitations

- **Top-5 exact match across the full day is not achievable from this dataset.** See the validation problem. The engine is exactly correct from any seed until the reference dataset's window artifact reaches the compared levels, roughly 640 events on this day.
- **Levels beyond 5 diverge earlier.** The window artifact reaches deeper levels first.
- **Class-3 divergences (silent absorption) are not self-detectable.** The engine can flag clamps and out-of-band prices on its own. It cannot know that a removal it honored cleanly corresponded to an Add it never saw. Those are found only by diffing.
- **Replace is handled natively, not decomposed.** LOBSTER decomposes exchange-level replaces into delete-then-add before export, so the LOBSTER path never emits one. ITCH carries replace as a single `U` message that does not include a side, so the parser cannot decompose it without duplicating the book's reference-to-side map. `OrderBook::Replace` resolves the side from the resting order instead, and `NormalizedMessage` gained type 8 and a second ID field for it.
- **No per-order FIFO within a level.** The book holds aggregate size per price. This is sufficient for the LOBSTER comparison (which is also aggregate) and insufficient for queue-position tracking, which is a later layer.
- **The LOBSTER reader loads everything into memory.** Fine for 624k rows; not viable for a full ITCH day. The ITCH front-end streams instead: `ItchReader` is a pull iterator over a fixed window, so working set is independent of file size. The order map remains the only structure that grows with the data.

## Benchmarks

| Tag | Data | Events | Load | Replay (book only) | Throughput | Hardware | Compiler | OS | Flags |
|---|---|---|---|---|---|---|---|---|---|
| `v0.1-lobster` | INTC 2012-06-21 L10 | 624,038 | 1,441 ms | 172 ms | ~3.6M ev/s | Apple M5 Max | Apple clang 21.0.0 arm64 | macOS 26.6.2 | `-O2 -g` |

Replay time excludes the reference diff (`--no-diff`).

ITCH front-end, framing plus header plus full decode, no book:

| Build | Data | Messages | Time | Throughput | Flags |
|---|---|---|---|---|---|
| release | PSX 2019-03-27, full venue | 61,784,530 | 1,291 ms | 47.9M msg/s | `-O2 -g`, assertions live |
| debug | PSX 2019-03-27, full venue | 61,784,530 | 11,008 ms | 5.6M msg/s | `-O0`, ASan + UBSan |

Both on Apple M5 Max, Apple clang 21.0.0 arm64, macOS 26.6.2. Neither build defines `-DNDEBUG`, so every assertion in the reader, decoder and book is active in both numbers. The sanitized build is roughly 8.5x slower, almost all of it `-O0` rather than the sanitizers.

## Roadmap

1. **ITCH 5.0 framing (MP1).** Done. Walks the 1.8 GB venue file to exactly end of file, decoding the shared header only.
2. **Locate map and symbol filter (MP2).** Done. Directory parsed to 8,712 entries, INTC resolved to locate 4135, 6 MB split file re-reading to `CleanEOF`.
3. **Full decode (MP3).** Done. All ten book-affecting types decoded and tested, verified against 61.8M messages venue-wide with the mapping self-checked against the raw histogram.
4. **Full-day validation from ITCH (MP4).** Reconstruct from an empty book at the `O` message with no seed, and diff event by event against a patched `martinobdl/ITCH` on the same input.
5. **Performance rewrite.** Arena-allocated order pool with `uint32_t` indices, intrusive FIFO per level, tick-indexed price array, `mmap` input. Measured against the `std::map` baseline above.
6. **Matching engine and fill simulation.** Shadow book for simulated orders (never touching the historical book), queue-position tracking distinguishing cancel-driven from execution-driven advancement, configurable latency, markout measurement.
7. **Strategy API.** `on_book_update` / `on_fill` callbacks; naive two-sided market maker, queue-aware market maker, liquidity-taking baseline. PnL, fill rate, markout at 100ms and 1s, inventory, slippage vs arrival.

## References

- LOBSTER data description: https://lobsterdata.com/info/DataStructure.php
- Nasdaq TotalView-ITCH 5.0 specification: https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf
- Nasdaq sample ITCH files: https://emi.nasdaq.com/ITCH/
- doctest: https://github.com/doctest/doctest
