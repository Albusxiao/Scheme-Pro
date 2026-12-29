//
// Created by Albus on 2026/9/20.
//

#ifndef SCHEME_PRO_EXCEPTION_H
#define SCHEME_PRO_EXCEPTION_H
#include <optional>
#include <stdexcept>
#include <string>
namespace SchemeException {
  enum class Position {
    Reader,
    Expander,
    Analyzer,
    Evaluator,
  };
  /**
   * @brief Represents a fatal error in the program driver
   */
  class Fatal_Error : public std::runtime_error {
   protected:
    std::optional<Position> position;

   public:
    Fatal_Error(const std::string&, std::optional<Position> = {});
  };
  /**
   * @brief Represents an infinite loop error in the program driver
   */
  class Infinite_Loop : public std::runtime_error {
   protected:
    std::optional<Position> position;

   public:
    Infinite_Loop(const std::string&, std::optional<Position> = {});
  };

  /**
   * @brief Basic exception class in Reader
   */
  class Reader_Error : public std::runtime_error {
   protected:
    std::optional<Position> position;

   public:
    Reader_Error(const std::string&, std::optional<Position> = {});
  };
  /**
   * @brief Represents an unexpected token error in the reader
   * like unexpected EOF , unacceptable parameters, etc.
   */
  class Unexpected_Token : public Reader_Error {
    using Reader_Error::Reader_Error;
  };
  /**
   * @brief Represents an invalid symbol error when parsing a symbol
   */
  class Invalid_Identifier : public Reader_Error {
    using Reader_Error::Reader_Error;
  };
  /**
   * @brief Represents a error in the reader driver
   */
  class Reading_Error : public Reader_Error {
    using Reader_Error::Reader_Error;
  };
  /**
   * @brief Represents a number overflow error in the reader
   */
  class Number_Overflow : public Reader_Error {
    using Reader_Error::Reader_Error;
  };

  /**
   * @brief Basic exception class in Analyzer
   */
  class Analyzer_Error : public std::runtime_error {
   protected:
    std::optional<Position> position;

   public:
    Analyzer_Error(const std::string&, std::optional<Position> = {});
  };
  /**
   * @brief Represents an incorrect form error in the analyzer
   */
  class Incorrect_Form : public Analyzer_Error {
    using Analyzer_Error::Analyzer_Error;
  };
  /**
   * @brief Represents a double definition error in the analyzer
   */
  class Double_Definition : public Analyzer_Error {
    using Analyzer_Error::Analyzer_Error;
  };

  /**
   * @brief Basic exception class in Evaluator
   */
  class Evaluator_Error : public std::runtime_error {
    using std::runtime_error::runtime_error;
  };
  /**
   * @brief Represents an unexpected type error while evaluating.
   */
  class Unexpected_Type : public Evaluator_Error {
    using Evaluator_Error::Evaluator_Error;
  };
  /**
   * @brief Represents a division by zero error while evaluating.
   */
  class Division_By_Zero : public Evaluator_Error {
    using Evaluator_Error::Evaluator_Error;
  };
  /**
   * @brief Represents a number overflow error while evaluating.
   */
  class Calculate_Overflow : public Evaluator_Error {
    using Evaluator_Error::Evaluator_Error;
  };
  /**
   * @brief Represents an argument arity error in the evaluator
   */
  class Arity_Error : public Evaluator_Error {
    using Evaluator_Error::Evaluator_Error;
  };
  /**
   * @brief Basic exception class in Expander
   */
  class Expander_Error : public std::runtime_error {
    using std::runtime_error::runtime_error;
  };
  /**
   * @brief Represents an invalid rule error in the expander
   */
  class Invalid_Rule : public Expander_Error {
    using Expander_Error::Expander_Error;
  };
  /**
   * @brief Represents an unmatchable datum error in the expander
   */
  class Unmatchable_Datum : public Expander_Error {
    using Expander_Error::Expander_Error;
  };
}  // namespace SchemeException
#endif  // SCHEME_PRO_EXCEPTION_H
