#pragma once

#include <QList>
#include <QString>

#include "core/Glossary.h"
#include "core/RequestProfile.h"

namespace gladtranslate {

struct TranslationRequest {
    QString sourceText;
    QString imageDataUrl;
    QString sourceLang;
    QString targetLang;
    QString styleId;
    QList<GlossaryEntry> matchedGlossary;
    QString modelId;
    QList<RequestParameter> parameters;
};

}  // namespace gladtranslate
