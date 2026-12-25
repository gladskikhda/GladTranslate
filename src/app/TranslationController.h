#pragma once

#include <memory>
#include <optional>

#include <QList>
#include <QObject>
#include <QString>

#include "core/Glossary.h"
#include "core/ModelProfiles.h"
#include "core/RequestProfile.h"
#include "core/TextChunker.h"
#include "gladllm/ConnectionConfig.h"
#include "models/TranslationModel.h"

namespace gladtranslate {

class GlossaryStore;
class RequestProfileStore;
class RuntimeHost;
class SettingsStore;

class TranslationController : public QObject
{
    Q_OBJECT

public:
    struct Job {
        QString sourceText;
        QString sourceLang;
        QString targetLang;
        QString styleId;
        QString glossaryId;
        QString modelId;
        int maxChunkChars = 0;
    };

    TranslationController(RuntimeHost &runtime, SettingsStore &settings, RequestProfileStore &requestProfiles, GlossaryStore &glossaryStore, QObject *parent = nullptr);
    ~TranslationController() override;

    static int chunkCharBudget(const ModelProfiles::TranslateRole &role);

    bool isRunning() const { return m_running; }
    void start(const Job &job);
    void stop();

signals:
    void chunkProgress(int current, int total);
    void deltaReceived(const QString &delta);
    void chunkFinished(const QString &trailingSeparator);
    void finished(bool ok, bool cancelled, const QString &error);

private:
    void startNextChunk(quint64 runId);
    void finishRun(bool ok, bool cancelled, const QString &error);

    RuntimeHost &m_runtime;
    SettingsStore &m_settings;
    RequestProfileStore &m_requestProfiles;
    GlossaryStore &m_glossaryStore;

    Job m_job;
    QList<TextChunk> m_chunks;
    int m_chunkIndex = 0;
    std::optional<Glossary> m_glossary;
    QList<RequestParameter> m_requestParams;
    gladllm::ConnectionConfig m_conn;
    std::unique_ptr<TranslationModel> m_model;
    bool m_running = false;
    bool m_cancelled = false;
    quint64 m_runId = 0;
};

}  // namespace gladtranslate
