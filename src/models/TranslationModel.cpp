#include "models/TranslationModel.h"

#include <algorithm>
#include <utility>

#include <QFutureWatcher>
#include <QHash>
#include <QPromise>
#include <QRegularExpression>

#include "core/LanguageCatalog.h"
#include "models/ChatTranslationModel.h"
#include "models/CompletionTranslationModel.h"

namespace gladtranslate {

namespace {

class ThinkTagFilter
{
public:
    QString feed(const QString &chunk)
    {
        m_pending += chunk;
        QString out;

        while (!m_pending.isEmpty()) {
            if (m_inThink) {
                const qsizetype closeIdx = m_pending.indexOf(kCloseTag);
                if (closeIdx >= 0) {
                    m_pending.remove(0, closeIdx + kCloseTag.size());
                    m_inThink = false;
                    continue;
                }
                const qsizetype keep = trailingPartialMatch(m_pending, kCloseTag);
                m_pending = keep > 0 ? m_pending.right(keep) : QString();
                break;
            }

            const qsizetype openIdx = m_pending.indexOf(kOpenTag);
            if (openIdx >= 0) {
                out += m_pending.left(openIdx);
                m_pending.remove(0, openIdx + kOpenTag.size());
                m_inThink = true;
                continue;
            }

            const qsizetype keep = trailingPartialMatch(m_pending, kOpenTag);
            if (keep > 0) {
                out += m_pending.left(m_pending.size() - keep);
                m_pending = m_pending.right(keep);
            } else {
                out += m_pending;
                m_pending.clear();
            }
            break;
        }
        return out;
    }

    QString flush()
    {
        // Drop an unclosed reasoning span so internal thoughts never leak as translation.
        if (m_inThink) {
            m_pending.clear();
            return {};
        }
        QString out = std::move(m_pending);
        m_pending.clear();
        return out;
    }

private:
    static qsizetype trailingPartialMatch(const QString &text, QLatin1StringView tag)
    {
        const qsizetype maxLen = (std::min)(text.size(), tag.size() - 1);
        for (qsizetype len = maxLen; len > 0; --len) {
            if (QStringView(text).right(len) == tag.left(len))
                return len;
        }
        return 0;
    }

    static constexpr QLatin1StringView kOpenTag{"<think>"};
    static constexpr QLatin1StringView kCloseTag{"</think>"};

    QString m_pending;
    bool m_inThink = false;
};

struct StreamContext {
    ThinkTagFilter filter;
    QString accumulated;
    TranslationModel::DeltaCallback onDelta;
    std::shared_ptr<bool> cancelled = std::make_shared<bool>(false);
    bool trimLeadingWhitespace = false;
    bool emittedContent = false;

    void emitVisible(QString visible)
    {
        if (trimLeadingWhitespace && !emittedContent) {
            qsizetype firstNonSpace = 0;
            while (firstNonSpace < visible.size() && visible.at(firstNonSpace).isSpace())
                ++firstNonSpace;
            if (firstNonSpace > 0)
                visible.remove(0, firstNonSpace);
        }
        if (visible.isEmpty())
            return;
        emittedContent = true;
        accumulated += visible;
        if (onDelta)
            onDelta(visible);
    }
};

QString replaceTokens(const QString &tmpl, const QRegularExpression &pattern, const QHash<QString, QString> &values, qsizetype extraReserve = 0)
{
    QString out;
    out.reserve(tmpl.size() + extraReserve);
    qsizetype pos = 0;
    auto it = pattern.globalMatch(tmpl);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        out += QStringView(tmpl).mid(pos, match.capturedStart() - pos);
        out += values.value(match.captured(1));
        pos = match.capturedEnd();
    }
    out += QStringView(tmpl).mid(pos);
    return out;
}

}  // namespace

TranslationModel::TranslationModel(const ModelProfiles::Profile &profile) : m_profile(profile)
{
    if (const ModelProfiles::TranslateRole *translateRole = ModelProfiles::translateRole(m_profile))
        m_role = *translateRole;
}

TranslationModel::~TranslationModel()
{
    abort();
    if (m_watcher) {
        m_watcher->disconnect();
        delete m_watcher.data();
        m_watcher = nullptr;
    }
}

std::unique_ptr<TranslationModel> TranslationModel::create(const ModelProfiles::Profile &profile)
{
    const ModelProfiles::TranslateRole *role = ModelProfiles::translateRole(profile);
    if (!role)
        return nullptr;
    if (role->wireProtocol == QLatin1String("completion"))
        return std::make_unique<CompletionTranslationModel>(profile);
    return std::make_unique<ChatTranslationModel>(profile);
}

QFuture<TranslationResult> TranslationModel::translateStream(const TranslationRequest &req, const gladllm::ConnectionConfig &conn, DeltaCallback onDelta)
{
    if (m_activeCancelled || m_watcher)
        abort();

    auto promise = std::make_shared<QPromise<TranslationResult>>();
    promise->start();
    QFuture<TranslationResult> future = promise->future();

    auto context = std::make_shared<StreamContext>();
    context->onDelta = std::move(onDelta);
    context->trimLeadingWhitespace = trimsLeadingWhitespace();
    m_activeCancelled = context->cancelled;

    const QUrl url = gladllm::LlamaClient::endpointUrl(conn.baseUrl, endpointPath());
    const QByteArray body = buildRequestBody(req, true);
    const QString modelId = !req.modelId.isEmpty() ? req.modelId : (!conn.modelId.isEmpty() ? conn.modelId : m_role.alias);

    const std::function<QString(const QByteArray &)> parser = [this](const QByteArray &sseData) { return parseStreamDelta(sseData); };

    QFuture<gladllm::HttpResponse> httpFuture =
        m_client.postJsonStream(url, body, conn.apiKey, modelId, conn.connectionTimeoutMs, conn.responseTimeoutMs, [context, parser](const QByteArray &dataPayload) {
            if (*context->cancelled)
                return;
            const QString rawDelta = parser(dataPayload);
            if (rawDelta.isEmpty())
                return;
            context->emitVisible(context->filter.feed(rawDelta));
        });

    auto *watcher = new QFutureWatcher<gladllm::HttpResponse>();
    m_watcher = watcher;
    QObject::connect(watcher, &QFutureWatcher<gladllm::HttpResponse>::finished, watcher, [this, watcher, promise, context]() {
        if (m_watcher == watcher)
            m_watcher = nullptr;
        const bool hasResponse = watcher->future().resultCount() > 0;
        const gladllm::HttpResponse response = hasResponse ? watcher->result() : gladllm::HttpResponse{};
        TranslationResult result;
        if (*context->cancelled) {
            result.ok = false;
            result.cancelled = true;
            result.text = std::move(context->accumulated);
        } else if (hasResponse && response.success) {
            context->emitVisible(context->filter.flush());
            result.ok = true;
            result.text = std::move(context->accumulated);
        } else {
            result.ok = false;
            result.text = std::move(context->accumulated);
            result.error = hasResponse ? response.error : QStringLiteral("Request cancelled");
        }
        promise->addResult(std::move(result));
        promise->finish();
        watcher->deleteLater();
    });
    watcher->setFuture(httpFuture);
    return future;
}

void TranslationModel::abort()
{
    if (m_activeCancelled) {
        *m_activeCancelled = true;
        m_activeCancelled.reset();
    }
    m_client.abort();
}

QString TranslationModel::formatGlossaryBlock(const QList<GlossaryEntry> &entries) const
{
    if (!m_role.glossarySupported || entries.isEmpty() || m_role.glossaryEntryTemplate.isEmpty())
        return {};

    static const QRegularExpression kGlossaryTokenPattern(QStringLiteral(R"(\{(source|target|note)\})"));
    QStringList formatted;
    formatted.reserve(entries.size());
    for (const GlossaryEntry &entry : entries) {
        const QHash<QString, QString> values = {
            {QStringLiteral("source"), entry.source},
            {QStringLiteral("target"), entry.target},
            {QStringLiteral("note"), entry.note},
        };
        formatted.append(replaceTokens(m_role.glossaryEntryTemplate, kGlossaryTokenPattern, values));
    }

    const QString separator = m_role.glossarySeparator.isEmpty() ? QStringLiteral("\n") : m_role.glossarySeparator;
    return m_role.glossaryHeader + formatted.join(separator) + m_role.glossaryFooter;
}

QString TranslationModel::formatStyleBlock(const QString &styleId, const QString &targetLang) const
{
    if (!m_role.stylesSupported || styleId.isEmpty())
        return {};
    for (const ModelProfiles::StylePreset &preset : m_role.styles) {
        if (preset.id == styleId)
            return ModelProfiles::styleAppliesToTarget(preset, targetLang) ? preset.prompt : QString();
    }
    return {};
}

QString TranslationModel::resolveTargetHeader(const QString &targetLang) const
{
    const auto it = m_role.targetHeaders.constFind(targetLang);
    if (it != m_role.targetHeaders.constEnd() && !it.value().isEmpty())
        return it.value();
    return LanguageCatalog::englishNameFor(targetLang);
}

QString TranslationModel::renderTemplate(const QString &tmpl, const TranslationRequest &req) const
{
    const bool hasExplicitSource = !req.sourceLang.isEmpty() && req.sourceLang.compare(QLatin1String("auto"), Qt::CaseInsensitive) != 0;
    const QHash<QString, QString> values = {
        {QStringLiteral("glossary_block"), formatGlossaryBlock(req.matchedGlossary)},
        {QStringLiteral("style_block"), formatStyleBlock(req.styleId, req.targetLang)},
        {QStringLiteral("source_lang"), hasExplicitSource ? LanguageCatalog::englishNameFor(req.sourceLang) : QString()},
        {QStringLiteral("target_lang"), LanguageCatalog::englishNameFor(req.targetLang)},
        {QStringLiteral("source_code"), hasExplicitSource ? req.sourceLang.toLower() : QString()},
        {QStringLiteral("target_code"), req.targetLang.toLower()},
        {QStringLiteral("target_header"), resolveTargetHeader(req.targetLang)},
        {QStringLiteral("source_text"), req.sourceText},
    };

    // Single-pass substitution prevents source text containing brace tokens from being expanded.
    static const QRegularExpression kTokenPattern(QStringLiteral(R"(\{(glossary_block|style_block|source_lang|target_lang|source_code|target_code|target_header|source_text)\})"));
    return replaceTokens(tmpl, kTokenPattern, values, req.sourceText.size());
}

void TranslationModel::mergeParameters(QJsonObject &body, const QList<RequestParameter> &overrides) const
{
    for (const RequestParameter &param : m_role.request)
        body.insert(param.name, RequestProfile::valueToJson(param.value));
    for (const RequestParameter &param : overrides)
        body.insert(param.name, RequestProfile::valueToJson(param.value));
}

}  // namespace gladtranslate
