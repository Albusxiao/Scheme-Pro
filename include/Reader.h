//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_READER_H
#define SCHEME_PRO_READER_H
#include <istream>
#include <optional>

#include "Datum.h"

namespace Reader {
  using namespace Datum_Utility;
  class CharStream {
   public:
    explicit CharStream(std::istream&);
    [[nodiscard]] int peek() const;
    int get();

   private:
    std::istream& in_;
    int line_ = 1;
  };
  std::optional<Datum> try_read_datum(CharStream&);

}  // namespace Reader
#endif