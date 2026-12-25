#include "models/ChatTranslationModel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace gladtranslate {

ChatTranslationModel::ChatTranslationModel(const ModelProfiles::Profile &profile) : TranslationModel(profile) {}

QString ChatTranslationModel::endpointPath() const
{
    return m_role.endpoint.isEmpty() ? QStringLiteral("/v1/chat/completions") : m_role.endpoint;
}

QByteArray ChatTranslationModel::buildRequestBody(const TranslationRequest &req, bool stream) const
{
    QJsonArray messages;
    if (!m_role.systemPrompt.isEmpty()) {
        QJsonObject systemMessage;
        systemMessage.insert(QStringLiteral("role"), QStringLiteral("system"));
        systemMessage.insert(QStringLiteral("content"), m_role.systemPrompt);
        messages.append(systemMessage);
    }

    const QString &userTemplate = (!req.sourceLang.isEmpty() && !m_role.userPromptWithSource.isEmpty()) ? m_role.userPromptWithSource : m_role.userPrompt;
    QJsonObject userMessage;
    userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
    userMessage.insert(QStringLiteral("content"), renderTemplate(userTemplate, req));
    messages.append(userMessage);

    QJsonObject body;
    const QString modelId = !req.modelId.isEmpty() ? req.modelId : m_role.alias;
    if (!modelId.isEmpty())
        body.insert(QStringLiteral("model"), modelId);
    body.insert(QStringLiteral("messages"), messages);
    body.insert(QStringLiteral("stream"), stream);
    mergeParameters(body, req.parameters);
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

QString ChatTranslationModel::parseStreamDelta(const QByteArray &sseData) const
{
    const QJsonDocument doc = QJsonDocument::fromJson(sseData);
    if (!doc.isObject())
        return {};
    const QJsonArray choices = doc.object().value(QStringLiteral("choices")).toArray();
    if (choices.isEmpty())
        return {};
    return choices.first().toObject().value(QStringLiteral("delta")).toObject().value(QStringLiteral("content")).toString();
}

}  // namespace gladtranslate
