#include "app/TranslationController.h"

#include <algorithm>
#include <limits>

#include <QFutureWatcher>
#include <QMetaObject>
#include <QPointer>

#include "config/GlossaryStore.h"
#include "config/RequestProfileStore.h"
#include "config/SettingsStore.h"
#include "core/TranslationRequest.h"
#include "core/TranslationResult.h"
#include "gladllm/ResolvedConnection.h"
#include "gladllm/RuntimeController.h"
#include "runtime/RuntimeHost.h"

namespace gladtranslate {

TranslationController::TranslationController(RuntimeHost &runtime, RequestProfileStore &requestProfiles, GlossaryStore &glossaryStore, QObject *parent)
    : QObject(parent), m_runtime(runtime), m_requestProfiles(requestProfiles), m_glossaryStore(glossaryStore)
{
}

TranslationController::~TranslationController()
{
    cancelQuietly();
}

int TranslationController::chunkCharBudget(const ModelProfiles::TranslateRole &role)
{
    constexpr int kDefaultBudget = 3000;
    constexpr int kPromptReserveTokens = 256;
    constexpr qint64 kCharsPerToken = 3;

    int tokenBudget = 0;
    if (role.maxOutput > 0)
        tokenBudget = role.maxOutput;
    if (role.maxContextTokens > 0) {
        const int ctxBudget = (std::max)(16, role.maxContextTokens - (std::max)(0, role.maxOutput) - kPromptReserveTokens);
        tokenBudget = tokenBudget > 0 ? (std::min)(tokenBudget, ctxBudget) : ctxBudget;
    }
    if (tokenBudget <= 0)
        return kDefaultBudget;
    const qint64 chars = static_cast<qint64>(tokenBudget) * kCharsPerToken;
    const qint64 maxInt = static_cast<qint64>((std::numeric_limits<int>::max)());
    return static_cast<int>(std::clamp<qint64>(chars, 16, maxInt));
}

void TranslationController::start(const Job &job)
{
    if (m_running)
        return;

    const ModelProfiles::Profile *profile = ModelProfiles::find(m_runtime.profiles(), job.modelId);
    if (!profile) {
        emit finished(false, false, tr("Model profile not found: %1").arg(job.modelId));
        return;
    }
    const ModelProfiles::TranslateRole *role = ModelProfiles::translateRole(*profile);
    if (!role) {
        emit finished(false, false, tr("Model profile does not support translation: %1").arg(job.modelId));
        return;
    }

    const bool isImageJob = !job.imageDataUrl.isEmpty();
    if (isImageJob) {
        m_chunks = {TextChunk{QString(), QString()}};
    } else {
        const int budget = job.maxChunkChars > 0 ? job.maxChunkChars : chunkCharBudget(*role);
        m_chunks = TextChunker::split(job.sourceText, budget);
        if (m_chunks.isEmpty()) {
            emit finished(true, false, QString());
            return;
        }
    }

    m_model = std::shared_ptr<TranslationModel>(TranslationModel::create(*profile));
    if (!m_model) {
        emit finished(false, false, tr("Translation model cannot be initialized: %1").arg(profile->id));
        return;
    }

    m_job = job;
    m_chunkIndex = 0;
    m_cancelled = false;
    m_running = true;
    m_glossary.reset();
    if (role->glossarySupported && !job.glossaryId.isEmpty())
        m_glossary = m_glossaryStore.findById(job.glossaryId);
    m_requestParams = m_requestProfiles.activeProfile().parameters;

    const quint64 runId = ++m_runId;
    const QString task = QString::fromLatin1(SettingsStore::kTaskTranslate);
    m_runtime.runtime().ensureConnectionReady(this, task, [this, runId](const gladllm::ResolvedConnection &conn) {
        if (runId != m_runId || m_cancelled)
            return;
        if (!conn.error.isEmpty() || conn.baseUrl.isEmpty()) {
            finishRun(false, false, conn.error.isEmpty() ? tr("Server not available") : conn.error);
            return;
        }
        m_conn = conn.toConnectionConfig();
        startNextChunk(runId);
    });
}

void TranslationController::stop()
{
    if (!m_running)
        return;
    cancelQuietly();
    emit finished(false, true, QString());
}

void TranslationController::cancelQuietly()
{
    if (!m_running)
        return;
    m_cancelled = true;
    ++m_runId;
    m_runtime.runtime().cancelPendingStart();
    if (m_model)
        m_model->abort();
    m_running = false;
    m_model.reset();
    m_chunks.clear();
    m_chunkIndex = 0;
    m_glossary.reset();
    m_requestParams.clear();
}

void TranslationController::startNextChunk(quint64 runId)
{
    if (runId != m_runId || m_cancelled)
        return;

    const bool isImageJob = !m_job.imageDataUrl.isEmpty();
    if (!isImageJob) {
        while (m_chunkIndex < m_chunks.size()) {
            const TextChunk &candidate = m_chunks.at(m_chunkIndex);
            if (!candidate.text.trimmed().isEmpty())
                break;
            emit chunkProgress(m_chunkIndex + 1, static_cast<int>(m_chunks.size()));
            if (!candidate.text.isEmpty())
                emit deltaReceived(candidate.text);
            emit chunkFinished(candidate.trailingSeparator);
            ++m_chunkIndex;
            if (runId != m_runId || m_cancelled)
                return;
        }
    }

    if (m_chunkIndex >= m_chunks.size()) {
        finishRun(true, false, QString());
        return;
    }

    const TextChunk &chunk = m_chunks.at(m_chunkIndex);
    emit chunkProgress(m_chunkIndex + 1, static_cast<int>(m_chunks.size()));

    TranslationRequest req;
    req.sourceText = chunk.text;
    req.imageDataUrl = m_job.imageDataUrl;
    req.sourceLang = m_job.sourceLang;
    req.targetLang = m_job.targetLang;
    req.styleId = m_job.styleId;
    req.modelId = m_conn.modelId;
    req.parameters = m_requestParams;
    if (m_glossary.has_value()) {
        // An image cannot be scanned for matching terms beforehand, so cap injected entries.
        constexpr qsizetype kMaxImageGlossaryEntries = 50;
        req.matchedGlossary = isImageJob ? m_glossary->entries.mid(0, kMaxImageGlossaryEntries) : m_glossary->matchForText(chunk.text);
    }

    auto *watch = new QFutureWatcher<TranslationResult>(this);
    const std::shared_ptr<TranslationModel> model = m_model;
    connect(watch, &QFutureWatcher<TranslationResult>::finished, this, [this, watch, model, runId, trailing = chunk.trailingSeparator]() {
        Q_UNUSED(model);
        const TranslationResult res = watch->future().resultCount() > 0 ? watch->result() : TranslationResult{false, false, {}, tr("No response")};
        watch->deleteLater();

        if (runId != m_runId)
            return;
        if (m_cancelled || res.cancelled) {
            finishRun(false, true, QString());
            return;
        }
        if (!res.ok) {
            finishRun(false, false, res.error.isEmpty() ? tr("Translation failed") : res.error);
            return;
        }
        emit chunkFinished(trailing);
        ++m_chunkIndex;
        startNextChunk(runId);
    });

    QPointer<TranslationController> self(this);
    auto onDelta = [self, runId](const QString &delta) {
        if (!self || delta.isEmpty())
            return;
        auto deliver = [self, runId, delta]() {
            if (!self || runId != self->m_runId || self->m_cancelled)
                return;
            emit self->deltaReceived(delta);
        };
        // Always queue delivery so stop() invoked from a UI slot never re-enters
        // LlamaClient's readyRead callback mid-stream.
        QMetaObject::invokeMethod(self.data(), deliver, Qt::QueuedConnection);
    };

    watch->setFuture(model->translateStream(req, m_conn, onDelta));
}

void TranslationController::finishRun(bool ok, bool cancelled, const QString &error)
{
    m_running = false;
    m_model.reset();
    m_chunks.clear();
    m_chunkIndex = 0;
    m_glossary.reset();
    m_requestParams.clear();
    emit finished(ok, cancelled, error);
}

}  // namespace gladtranslate
