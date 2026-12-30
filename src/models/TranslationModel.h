#pragma once

#include <functional>
#include <memory>

#include <QByteArray>
#include <QFuture>
#include <QFutureWatcher>
#include <QJsonObject>
#include <QPointer>
#include <QString>

#include "core/ModelProfiles.h"
#include "core/TranslationRequest.h"
#include "core/TranslationResult.h"
#include "gladllm/ConnectionConfig.h"
#include "gladllm/LlamaClient.h"
#include "gladllm/OpenAiStream.h"

namespace gladtranslate {

class TranslationModel
{
    Q_DISABLE_COPY_MOVE(TranslationModel)

public:
    using DeltaCallback = std::function<void(const QString &delta)>;

    explicit TranslationModel(const ModelProfiles::Profile &profile);
    virtual ~TranslationModel();

    static std::unique_ptr<TranslationModel> create(const ModelProfiles::Profile &profile);

    QFuture<TranslationResult> translateStream(const TranslationRequest &req, const gladllm::ConnectionConfig &conn, DeltaCallback onDelta);
    void abort();

    virtual QByteArray buildRequestBody(const TranslationRequest &req, bool stream) const = 0;
    virtual QString parseStreamDelta(const QByteArray &sseData) const = 0;
    virtual QString endpointPath() const = 0;
    virtual bool trimsLeadingWhitespace() const { return false; }

    const ModelProfiles::Profile &profile() const { return m_profile; }
    const ModelProfiles::TranslateRole &role() const { return m_role; }

protected:
    QString formatGlossaryBlock(const QList<GlossaryEntry> &entries) const;
    QString formatStyleBlock(const QString &styleId, const QString &targetLang) const;
    QString resolveTargetHeader(const QString &targetLang) const;
    QString renderTemplate(const QString &tmpl, const TranslationRequest &req) const;
    void mergeParameters(QJsonObject &body, const QList<RequestParameter> &overrides) const;

    ModelProfiles::Profile m_profile;
    ModelProfiles::TranslateRole m_role;

private:
    gladllm::LlamaClient m_client;
    std::shared_ptr<bool> m_activeCancelled;
    QPointer<QFutureWatcher<gladllm::OpenAiStreamResult>> m_watcher;
};

}  // namespace gladtranslate
