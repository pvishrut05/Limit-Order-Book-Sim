#ifndef ITCHWRITER_H
#define ITCHWRITER_H

#include "../TopOfBook.h"

#include <cstdint>
#include <fstream>
#include <string>



class ReplayWriter{
    public:
        ReplayWriter(const std::string& messagePath, const std::string& bookPath, int lvls);

        bool is_open() const {return msg_.is_open() && book_.is_open();}
        
        void writeMessage(uint64_t ts_ns, uint8_t type,
                      uint64_t id, uint64_t new_id, uint64_t size,
                      int64_t price, int8_t direction, int64_t exec_price);

        void writeBook(uint64_t ts_ns, const TopOfBook& top);

        uint64_t rows() const { return rows_; }
    
    private:
        std::ofstream msg_;
        std::ofstream book_;
        int lvls;
        uint64_t rows_ = 0;
};






#endif