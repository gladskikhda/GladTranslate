#include "models/CompletionTranslationModel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace gladtranslate {

CompletionTranslationModel::CompletionTranslationModel(const ModelProfiles::Profile &profile) : TranslationModel(profile) {}

QString CompletionTranslationModel::endpointPath() const
{
    return m_role.endpoint.isEmpty() ? QStringLiteral("/v1/completions") : m_role.endpoint;
}

QByteArray CompletionTranslationModel::buildRequestBody(const TranslationRequest &req, bool stream) const
{
    QJsonObject body;
    const QString modelId = !req.modelId.isEmpty() ? req.modelId : m_role.alias;
    if (!modelId.isEmpty())
        body.insert(QStringLiteral("model"), modelId);
    body.insert(QStringLiteral("prompt"), renderTemplate(m_role.completionPrompt, req));
    body.insert(QStringLiteral("stream"), stream);
    mergeParameters(body, req.parameters);
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

QString CompletionTranslationModel::parseStreamDelta(const QByteArray &sseData) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(sseData);
    if (!doc.isObject())
        return {};
    const QJsonArray choices = doc.object().value(QStringLiteral("choices")).toArray();
    if (choices.isEmpty())
        return {};
    return choices.first().toObject().value(QStringLiteral("text")).toString();
}

}  // namespace gladtranslate
