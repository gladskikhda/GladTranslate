#pragma once

#include "models/TranslationModel.h"

namespace gladtranslate {

class ChatTranslationModel final : public TranslationModel
{
public:
    explicit ChatTranslationModel(const ModelProfiles::Profile &profile);

    QByteArray buildRequestBody(const TranslationRequest &req, bool stream) const override;
    QString parseStreamDelta(const QByteArray &sseData) const override;
    QString endpointPath() const override;
};

}  // namespace gladtranslate
