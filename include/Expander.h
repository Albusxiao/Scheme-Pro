#ifndef SCHEME_PRO_EXPANDER_H
#define SCHEME_PRO_EXPANDER_H

#include "Datum.h"
#include "Frame.h"

#include <memory>
#include <optional>

namespace Expander {
    class Expander {
        struct Impl;
        std::unique_ptr<Impl> impl_;
    public:
        Expander();
        ~Expander();
        Expander(Expander&&) noexcept;
        Expander& operator=(Expander&&) noexcept;
        Expander(const Expander&) = delete;
        Expander& operator=(const Expander&) = delete;

        std::optional<Datum_Utility::Datum> expand_top_level(const Datum_Utility::Datum&);
        void register_aliases(Frame::CompileEnv&) const;
    };
}

#endif
