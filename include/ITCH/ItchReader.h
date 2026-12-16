#ifndef ITCHREADER_H
#define ITCHREADER_H


#include <string>
#include <cstdint>
#include "ItchMessage.h"
using namespace std;

class ItchReader{
public:
    enum class Termination { Running, CleanEOF, TrailingBytes, TruncatedBody };

    explicit ItchReader(const string& filename, size_t bytes = 1u << 20); //1u is unsigned 2, doing << by 20 is basically 2^20

    bool next(ItchMessage& out);

    Termination termination() const;
    size_t trailingBytes() const;
    uint64_t bytesConsumed() const;
    uint64_t messagesSeen() const;
    bool isOpen() const;



private:
    std::vector<uint8_t> buf_;
    size_t   pos_ = 0;
    size_t   end_ = 0;
    std::ifstream file_;
    bool     file_exhausted_ = false;
    uint64_t bytes_consumed_ = 0;
    uint64_t messages_seen_  = 0;
    Termination termination_ = Termination::Running;
    size_t   trailing_bytes_ = 0;










};



#endif