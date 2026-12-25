#pragma once

#include <QString>

namespace gladtranslate {

struct TranslationResult {
    bool ok = false;
    bool cancelled = false;
    QString text;
    QString error;
};

}  // namespace gladtranslate
