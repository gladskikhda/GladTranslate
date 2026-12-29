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

    const bool hasExplicitSource = !req.sourceLang.isEmpty() && req.sourceLang.compare(QLatin1String("auto"), Qt::CaseInsensitive) != 0;
    QJsonObject userMessage;
    userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
    if (!req.imageDataUrl.isEmpty()) {
        QString imageTemplate;
        if (hasExplicitSource && !m_role.imageUserPromptWithSource.isEmpty())
            imageTemplate = m_role.imageUserPromptWithSource;
        else if (!m_role.imageUserPrompt.isEmpty())
            imageTemplate = m_role.imageUserPrompt;
        else if (hasExplicitSource && !m_role.userPromptWithSource.isEmpty())
            imageTemplate = m_role.userPromptWithSource;
        else
            imageTemplate = m_role.userPrompt;

        const QJsonObject textPart{
            {QStringLiteral("type"), QStringLiteral("text")},
            {QStringLiteral("text"), renderTemplate(imageTemplate, req)},
        };
        const QJsonObject imagePart{
            {QStringLiteral("type"), QStringLiteral("image_url")},
            {QStringLiteral("image_url"), QJsonObject{{QStringLiteral("url"), req.imageDataUrl}}},
        };
        userMessage.insert(QStringLiteral("content"), QJsonArray{textPart, imagePart});
    } else {
        const QString &userTemplate = (hasExplicitSource && !m_role.userPromptWithSource.isEmpty()) ? m_role.userPromptWithSource : m_role.userPrompt;
        userMessage.insert(QStringLiteral("content"), renderTemplate(userTemplate, req));
    }
    messages.append(userMessage);

    QJsonObject body;
    mergeParameters(body, req.parameters);
    const QString modelId = !req.modelId.isEmpty() ? req.modelId : m_role.alias;
    if (!modelId.isEmpty())
        body.insert(QStringLiteral("model"), modelId);
    body.insert(QStringLiteral("messages"), messages);
    body.insert(QStringLiteral("stream"), stream);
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
