//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_READER_H
#define SCHEME_PRO_READER_H
#include <iostream>

#include "Datum.h"

namespace Lexer {
  /**
   * @brief The CharSets class provides utility functions for character
   * classification. It defines various character sets used in the lexical
   * analysis of the input source code to ensure the validity of identifiers,
   * numbers, and other tokens according to the Scheme's syntax rules.
   */

}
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
  Datum read_datum(CharStream& stream);

}  // namespace Reader
#endif