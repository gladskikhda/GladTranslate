#pragma once

#include "models/TranslationModel.h"

namespace gladtranslate {

class CompletionTranslationModel final : public TranslationModel
{
public:
    explicit CompletionTranslationModel(const ModelProfiles::Profile &profile);

    QByteArray buildRequestBody(const TranslationRequest &req, bool stream) const override;
    QString parseStreamDelta(const QByteArray &sseData) const override;
    QString endpointPath() const override;
    bool trimsLeadingWhitespace() const override { return true; }
};

}  // namespace gladtranslate
