# LOBSim: Limit Order Book Reconstruction Engine

A C++20 engine that replays historical Nasdaq market data message by message and rebuilds the full limit order book after every event. It reads two front-ends: LOBSTER's CSV exports, and the raw Nasdaq TotalView-ITCH 5.0 binary feed. Every book it produces is checked against an independently written reconstruction.

This is the foundation for a backtesting engine with realistic fill simulation — queue position, latency, adverse selection — on top of a book that has been proven correct first.

## Quick start

Build. Two directories, because the build type is fixed at configure time:

```bash
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release && cmake --build build/release -j
cmake -S . -B build/debug   -DCMAKE_BUILD_TYPE=Debug   && cmake --build build/debug   -j
```

Run the tests:

```bash
./build/debug/test            # debug build, so the sanitizers are active
```

Replay a LOBSTER day and diff against its reference book:

```bash
./build/release/replay \
  --messages data/INTC_2012-06-21_34200000_57600000_message_10.csv \
  --book     data/INTC_2012-06-21_34200000_57600000_orderbook_10.csv \
  --seed 1 --levels 5
```

Scan a raw ITCH file — framing, type histogram, system events, decode check:

```bash
./build/release/replay --itch data/itch/20190327.PSX_ITCH_50
```

Pull one symbol out of a venue-wide file:

```bash
./build/release/replay --itch data/itch/20190327.PSX_ITCH_50 --symbol INTC --split out
```

Replay that symbol from an empty book and write the comparison CSVs:

```bash
./build/release/replay --itch out --replay --levels 10 \
  --out-messages mine_message.csv --out-book mine_book_10.csv
```

Diff against the independent reconstruction:

```bash
python3 tools/compare_books.py \
  --mine-messages mine_message.csv --mine-book mine_book_10.csv \
  --ref-messages ref/out/03272019.PSX_ITCH50_INTC_message.csv \
  --ref-book     ref/out/03272019.PSX_ITCH50_INTC_book_10.csv
```

Exit codes: `0` clean, `1` a check failed, `2` usage or file error.

## Status

| Stage | State |
|---|---|
| LOBSTER CSV front-end, book, diff harness | done |
| ITCH framing and file walk | done |
| Locate map and single-symbol split | done |
| Full ITCH message decode | done |
| Replay from an empty book, strict references | done |
| Reference reconstructor patched to the comparison format | done |
| Event-by-event diff against that reference | **done, exact match** |
| Per-symbol trading-state machine | deferred to multi-symbol |
| Multi-symbol replay | next |

## Results

### LOBSTER — INTC, 2012-06-21

| Metric | Value |
|---|---|
| Messages | 624,040 |
| Events replayed after seed | 624,038 |
| Replay time, book only | 172 ms (~3.6M events/sec) |
| Distinct order IDs | 304,790 |
| Divergences from reference | 118, all traced to the dataset |

### ITCH — PSX, 2019-03-27

Full venue file, 8,712 symbols:

| Metric | Value |
|---|---|
| Messages | 61,784,530 |
| Bytes consumed | 1,846,164,990 of 1,846,164,990 |
| Throughput, release | 47.9M msg/sec |
| Throughput, ASan + UBSan | 5.6M msg/sec, no diagnostics |
| Timestamp regressions, length mismatches, unknown types | 0 |

INTC alone, locate 4135:

| Metric | Value |
|---|---|
| Messages in the split file | 200,889 (6.1 MB, 304x smaller) |
| Normalized events | 192,168 |
| Applied to the book | 192,106 |
| Unknown order references | 0 |
| Replay throughput | 12.0M book events/sec |
| Peak concurrent resting orders | 94 |
| Book at the close | empty |
| Rows compared against the reference | 192,167 |
| Differences | **0** |

**Exact match against an independent reconstruction across 192,167 events, from an empty book, with every order reference resolved.** Both the message stream and the top-10 book agree on every row — price, size, side, event type and order identity — between two implementations that share no code and read the same bytes.

88,921 adds against a peak of 94 concurrent orders — roughly 950 adds per resting order. Cancels and deletes outrun executions 102 to 1 venue-wide, against 9.9 to 1 on LOBSTER's Nasdaq INTC day in 2012. The thinner the venue, the more the resting population churns without trading.

## The validation problem, and why ITCH

The original plan was to replay LOBSTER's message file and assert that the top 5 levels match its orderbook file at every event. That is not achievable from a level-10 LOBSTER file, and the reason is a property of the data rather than the code.

LOBSTER's message file only contains events whose price fell inside the top N levels at the time. An order resting 30 levels deep never appears when it is added. If the market later moves toward it and it enters the window, the depth shows up in the orderbook file with no message that put it there — and if it is then cancelled, the cancel does appear.

Seeding from a reference row does not fix it. Ten levels on a penny-spread stock like INTC is about ten cents of coverage; INTC moved 116 ticks that day. Every tick past the edge of the seed band brought in depth whose adds were never in the stream. From any seed point, a contaminated price first reaches level 5 after roughly 640 events.

All 118 divergences were audited and sorted into three classes: depth outside the seed band that the engine never saw added, removals the engine correctly refused to take negative, and eight rows traced by per-removal accounting to the window sliding sideways. None was attributable to a defect in the engine.

**Exact full-day top-5 match cannot be produced from a level-10 LOBSTER file by any implementation.** The information is not in the file. Reconstructing from the raw ITCH feed removes the bound: no window, no seed, and every add present from the start of the day.

## Architecture

```
LOBSTER CSV reader ──┐
                     ├──▶ NormalizedMessage ──▶ apply() ──▶ OrderBook ──▶ TopOfBook ──▶ BookDiff
ItchReader ─→ decode ┘                                                        ▲
                                                                              │
                                                    ReferenceBookReader ──────┘
```

`NormalizedMessage` is a flat struct and the contract between every layer. `apply()` is a free function taking one message; it does not know where the message came from, which is what lets two front-ends feed one engine.

`OrderBook` is deliberately the simple version — two sorted maps holding aggregate size per price, one hash map so removals can find their order by ID. It was built first because it is easy to get right, and the performance rewrite comes after the validation, so that it is measured against a correct baseline.

A few things worth knowing about the ITCH side:

- **Prices are the raw value in 1/10000 of a dollar**, the same unit LOBSTER uses. No tick conversion anywhere.
- **`X`, `D` and `E` carry no price and no side.** The exchange sent them on the `A` and expects the consumer to have kept them, so those messages carry `PRICE_ABSENT` and `SIDE_ABSENT` and the book reads its own record. A second lookup table in the parser would just duplicate `orders_`.
- **An unknown order reference is a hard failure on the ITCH path.** Replaying from the start of the day with the complete feed means every removal references an order that was added, so a miss is a bug. The LOBSTER path opts into tolerance, because there a missing add is a property of the data.
- **Replace is native.** ITCH's `U` carries both references, a new size and a new price, but no side — so only the book can resolve it. LOBSTER decomposes replaces before export, so this path had never seen one until the ITCH feed delivered 8,073 of them for INTC alone.

### Layout

```
include/            headers              include/ITCH/   ITCH front-end headers
src/                engine               src/ITCH/       ITCH front-end
bench/              benchmarks
tests/              doctest cases        ref/            patched reference reconstructor
third_party/        doctest.h            data/           input files (gitignored)
doc/                run captures, notes  build/          out-of-source builds (gitignored)
```

## Data

**LOBSTER sample:** https://lobsterdata.com/info/DataSamples.php — download `LOBSTER_SampleFile_INTC_2012-06-21_10.zip` into `data/`. The numbers in the filenames are milliseconds after midnight: 34200000 is 09:30:00.

**Raw ITCH:** Nasdaq's public server at https://emi.nasdaq.com/ITCH/.

```bash
mkdir -p data/itch && cd data/itch
curl -f -C - -O "https://emi.nasdaq.com/ITCH/Nasdaq%20PSX%20ITCH/20190327.PSX_ITCH_50.gz"
gunzip -t 20190327.PSX_ITCH_50.gz && gunzip -k 20190327.PSX_ITCH_50.gz
```

817 MB compressed, 1.85 GB decompressed. Always pass `-f` to curl — without it a 404 is saved to disk under the requested filename and fails confusingly later. Nasdaq has pruned the `.md5sum` sidecars for older dates, so `gunzip -t` is the integrity check; it verifies the CRC and length over the whole stream, which covers truncation and any corrupted byte.

## Flags

| Flag | Arg | Meaning |
|---|---|---|
| `--messages` | path | LOBSTER message CSV |
| `--book` | path | LOBSTER orderbook CSV |
| `--seed` | row | Reference row to seed from before replay. Default 1. |
| `--levels` | N | Levels per side to compare or print. Default 5. |
| `--limit` | N | Stop after N messages. |
| `--no-diff` | — | Skip the reference comparison. Timing runs only. |
| `--itch` | path | Scan a raw ITCH BinaryFILE. Excludes the LOBSTER flags. |
| `--symbol` | TICKER | With `--itch`, resolve this symbol's locate from the directory. |
| `--split` | path | With `--symbol`, write the single-symbol file and verify it. |
| `--replay` | — | With `--itch`, replay into an empty book. |
| `--full-directory` | — | Walk the whole file for the directory pass instead of stopping early. |
| `--out-messages` | path | With `--replay`, write the message CSV for comparison. |
| `--out-book` | path | With `--replay`, write the book CSV for comparison. |

## Tests

```bash
./build/debug/test                 # all cases
./build/debug/test -ltc            # list them
./build/debug/test -tc="*replace*" # run a subset
```

Run under the debug build so AddressSanitizer and UndefinedBehaviorSanitizer are active. Coverage spans the byte-order helpers including high-bit timestamps, the length table, the reader's three terminations and its buffer-straddle path, the locate map and its early break, the splitter, per-type decode against hand-built byte arrays, the book's add, cancel, delete, execute and replace paths against known and unknown IDs, share conservation, and the diff harness.

`tests/ItchFixture.h` builds synthetic ITCH messages field by field and checks each one against the length table, so a wrong fixture fails loudly instead of making the reader look broken.

## Known limitations

- **Full-day top-5 match is not achievable from a level-10 LOBSTER file.** See above. The ITCH path removes this.
- **Class-3 divergences are not self-detectable.** The engine can flag clamps and out-of-band prices itself. It cannot know that a removal it honored cleanly corresponded to an add it never saw.
- **No per-order FIFO within a level.** The book holds aggregate size per price, which is enough for an aggregate comparison and not enough for queue-position tracking.
- **No trading-state machine yet.** ITCH's `H` messages are decoded but their state is not retained, so the crossed-book check stays off on that path. A halted book may legitimately cross. Deferred to the multi-symbol stage, where internal invariants replace per-symbol diffing.
- **Cross messages are untested against real data.** PSX ran zero `Q` messages that day, venue-wide. The decoder's fixture test is the only check it will ever have.
- **One book at a time.** Multi-symbol replay is the next scaling step.

## Benchmarks

Apple M5 Max, Apple clang 21.0.0 arm64, macOS 26.6.2. Neither build defines `-DNDEBUG`, so every assertion in the reader, decoder and book is active in all of these numbers.

| What | Data | Events | Time | Throughput | Build |
|---|---|---|---|---|---|
| Book replay | INTC 2012-06-21, LOBSTER | 624,038 | 172 ms | 3.6M ev/s | `-O2 -g` |
| ITCH scan + decode | PSX 2019-03-27, full venue | 61,784,530 | 1,291 ms | 47.9M msg/s | `-O2 -g` |
| ITCH scan + decode | PSX 2019-03-27, full venue | 61,784,530 | 11,008 ms | 5.6M msg/s | `-O0` + ASan/UBSan |
| ITCH replay into book | INTC split | 192,106 | 16 ms | 12.0M ev/s | `-O2 -g` |

The sanitized build is about 8.5x slower, almost all of it `-O0` rather than the sanitizers.

### Baseline for the book rewrite

The numbers to beat, measured on the `std::map` book with assertions compiled out and one book per symbol:

```bash
cmake -S . -B build/bench -DLOBSIM_BENCH=ON -DLOBSIM_ASSERTS=OFF && cmake --build build/bench -j
./build/bench/bench/bench_book
./build/bench/bench/bench_itch data/itch/20190327.PSX_ITCH_50
./build/bench/bench/latency data/itch/20190327.PSX_ITCH_50
```

Full PSX day, median of three runs:

| Stage | Time | Throughput |
|---|---|---|
| Read | 700 ms | 88.2M msg/s |
| Read + decode | 1,280 ms | 48.3M msg/s |
| Read + decode + book | 6,334 ms | 9.75M msg/s |

Book updates alone run at about 11M events/s, a mean of about 90 ns per event. `latency` times batches of 64 events because the macOS clock only advances every 41 ns, so its percentiles are batch averages, not single-event latency. Use `--batch 1` for single events on a machine with a finer clock.

## Validating against an independent reconstructor

MP4 diffs against `martinobdl/ITCH` rather than against LOBSTER, so that the comparison is between two implementations reading the same bytes.

`meatpy` was evaluated first and rejected: it truncates timestamps to microseconds, which breaks any join on a nanosecond feed; it emits prices as floats in dollars; its recorder snapshots the book *before* applying each event while stamping the row with that event's timestamp; and it emits no row at all for non-displayable trades.

`martinobdl` keeps integer nanosecond timestamps, records state after the event, and emits a row for `P` while correctly leaving the book unchanged. It lives patched in `ref/`, with the changes confined to output format — integer prices instead of doubles, the original ITCH letter preserved so partial cancels and full deletes stay distinct, LOBSTER type numbering, event sizes rather than remaining quantities, and ask-before-bid column order.

**The reference is frozen.** `ref/` is gitignored, so the patches live in `tools/martinobdl-lobsim-format.patch` against upstream commit `2c3ab03`, with `tools/martinobdl-README.txt` giving the clone-apply-build steps. Any further change needs a citation to the ITCH specification, decided before looking at which way it moves the comparison. A reference edited until it agrees is a mirror, and a clean diff against a mirror proves nothing while looking identical to a real result.

## Roadmap

1. **Multi-symbol replay.** One book per locate across the whole venue file, with the trading-state machine and internal invariants standing in for per-symbol diffing.
2. **Performance rewrite.** Arena-allocated order pool with `uint32_t` indices, intrusive FIFO per level, tick-indexed price array, `mmap` input — measured against the `std::map` baseline above.
3. **Matching engine and fill simulation.** A shadow book for simulated orders that never touches the historical one, queue-position tracking that distinguishes cancel-driven from execution-driven advancement, configurable latency, markout measurement.
4. **Strategy API.** `on_book_update` and `on_fill` callbacks; a naive two-sided market maker, a queue-aware one, and a liquidity-taking baseline. PnL, fill rate, markout at 100 ms and 1 s, inventory, slippage against arrival.

## References

- LOBSTER data description: https://lobsterdata.com/info/DataStructure.php
- Nasdaq TotalView-ITCH 5.0 specification: https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHspecification.pdf
- Nasdaq sample ITCH files: https://emi.nasdaq.com/ITCH/
- Reference reconstructor: https://github.com/martinobdl/ITCH
- doctest: https://github.com/doctest/doctest
