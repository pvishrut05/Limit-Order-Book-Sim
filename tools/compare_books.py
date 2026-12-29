#!/usr/bin/env python3
"""
Lockstep comparison of two message/book CSV pairs produced by independent
reconstructions of the same ITCH file.

Both tools emit one message row and one book row per book-affecting event in
feed order, so the files are row-aligned and no join is needed. (time, type,
id) is still compared first on every row as a guard: if it ever disagrees the
files have drifted out of alignment, and every difference after that point is
noise, so we stop there.

Usage:
  compare_books.py --mine-messages A.csv --mine-book B.csv \
                   --ref-messages  C.csv --ref-book  D.csv [--detail 10]
"""

import argparse
import csv
import sys
from collections import Counter

KEY = ("time", "type", "id")


def rows(path):
    with open(path, newline="") as f:
        r = csv.DictReader(f)
        if r.fieldnames is None:
            sys.exit(f"{path}: empty file")
        for i, row in enumerate(r, start=1):
            yield i, row


def norm(v):
    """Compare numerically where possible so '0' == '0.0' and '' stays ''."""
    if v is None:
        return ""
    v = v.strip()
    if v == "":
        return ""
    try:
        return int(v)
    except ValueError:
        pass
    try:
        return float(v)
    except ValueError:
        return v


def compare(mine_path, ref_path, label, detail, key_cols):
    mine = rows(mine_path)
    ref = rows(ref_path)

    cols_mine = None
    cols_ref = None

    by_col = Counter()          # column -> differing rows
    by_type_col = Counter()     # (type, column) -> differing rows
    shown = 0
    compared = 0
    first_diff_row = None

    print(f"\n{'=' * 70}\n{label}\n{'=' * 70}")

    while True:
        a = next(mine, None)
        b = next(ref, None)

        if a is None and b is None:
            break
        if a is None:
            print(f"  reference has more rows: mine ended at {compared}")
            break
        if b is None:
            print(f"  mine has more rows: reference ended at {compared}")
            break

        ia, ra = a
        ib, rb = b
        compared += 1

        if cols_mine is None:
            cols_mine, cols_ref = list(ra.keys()), list(rb.keys())
            if cols_mine != cols_ref:
                print(f"  column sets differ\n    mine: {cols_mine}\n    ref:  {cols_ref}")
                return False

        # ---- alignment guard --------------------------------------------
        for k in key_cols:
            if k in ra and norm(ra[k]) != norm(rb[k]):
                print(f"  ROWS OUT OF ALIGNMENT at row {ia}")
                print(f"    key column '{k}': mine={ra[k]!r} ref={rb[k]!r}")
                print(f"    mine: {ra}")
                print(f"    ref : {rb}")
                print("  stopping; differences past this point are meaningless")
                return False

        # ---- payload -----------------------------------------------------
        diffs = [c for c in cols_mine if norm(ra[c]) != norm(rb[c])]
        if diffs:
            if first_diff_row is None:
                first_diff_row = ia
            t = ra.get("type", "?")
            for c in diffs:
                by_col[c] += 1
                by_type_col[(t, c)] += 1

            if shown < detail:
                shown += 1
                print(f"\n  --- difference {shown} at row {ia} "
                      f"(type {t}, id {ra.get('id', '?')}) ---")
                for c in diffs:
                    print(f"      {c:<12} mine={ra[c]!r:<16} ref={rb[c]!r}")

    print(f"\n  rows compared      {compared}")
    print(f"  rows with a diff   {sum(1 for _ in ()) if False else '-'}"
          if False else f"  first differing row {first_diff_row if first_diff_row else '-'}")

    if not by_col:
        print("  no differences")
        return True

    print("\n  differing rows by column")
    for c, n in by_col.most_common():
        print(f"      {c:<12} {n:>10}")

    print("\n  differing rows by (type, column)")
    for (t, c), n in sorted(by_type_col.items(), key=lambda kv: -kv[1]):
        print(f"      type {t:<3} {c:<12} {n:>10}")

    return False


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--mine-messages", required=True)
    p.add_argument("--mine-book",     required=True)
    p.add_argument("--ref-messages",  required=True)
    p.add_argument("--ref-book",      required=True)
    p.add_argument("--detail", type=int, default=10,
                   help="how many differing rows to print in full")
    a = p.parse_args()

    ok_msg = compare(a.mine_messages, a.ref_messages,
                     "MESSAGES", a.detail, KEY)
    ok_book = compare(a.mine_book, a.ref_book,
                      "BOOK", a.detail, ("time",))

    print(f"\n{'=' * 70}")
    print(f"  messages  {'MATCH' if ok_msg else 'DIFFER'}")
    print(f"  book      {'MATCH' if ok_book else 'DIFFER'}")
    print(f"{'=' * 70}")

    sys.exit(0 if (ok_msg and ok_book) else 1)


if __name__ == "__main__":
    main()