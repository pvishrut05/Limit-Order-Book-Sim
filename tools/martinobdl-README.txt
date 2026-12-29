Reference reconstructor: martinobdl/ITCH
Upstream: https://github.com/martinobdl/ITCH
Frozen at commit 2c3ab0305ab51788ce3283d176e13d6b2910e62b (2021-10-23)

To reproduce:

  git clone https://github.com/martinobdl/ITCH.git ref/martinobdl
  cd ref/martinobdl
  git checkout 2c3ab0305ab51788ce3283d176e13d6b2910e62b
  git apply ../../tools/martinobdl-lobsim-format.patch
  make

Then, with a decompressed ITCH file named MMDDYYYY.VENUE_ITCH50:

  ./bin/BookConstructor <file> <book_dir>/ <msg_dir>/ 10 INTC

The patch changes output format only, with one exception noted below.

  include/utility.hpp     #include <cstdint> so the typedefs compile on a
                          current toolchain; price_type double -> int64_t
  src/utility.cpp         seconds_ns(), nanoseconds -> "34200.005742728"
  src/Reader.cpp          stop dividing prices by 10000
  include/Message.hpp     rawType member: the original ITCH letter, which
  src/Message.cpp         setType() collapses (D and X both become 'D')
  src/Message.cpp         getString() rewritten to the comparison format
  src/OrderBook.cpp       book rows ask-before-bid, formatted timestamp
  src/BookConstructor.cpp both CSV headers

NOT PURELY COSMETIC: price_type changing from double to int64_t changes the
key type of the book's price maps. Behaviourally identical, since the doubles
were deterministic functions of the same integers and no order ever landed on
a different level, but it is a change inside the reconstruction rather than
in the output. Recorded here so it is not discovered later.

FROZEN. Any further change needs a citation to a section of the ITCH
specification, decided before looking at which way it moves the comparison.
