#include "runtime/SelfTestController.h"

#include <QElapsedTimer>
#include <QFutureWatcher>

#include "config/SettingsStore.h"
#include "core/TranslationRequest.h"
#include "core/TranslationResult.h"
#include "gladllm/ConnectionConfig.h"
#include "gladllm/RuntimeController.h"

using gladllm::CheckFailure;
using gladllm::checkFailureKey;
using gladllm::ResolvedConnection;
using gladllm::RuntimeController;

namespace gladtranslate {

SelfTestController::SelfTestController(SettingsStore &settings, RuntimeController &runtime, const QList<ModelProfiles::Profile> &profiles, QObject *parent)
    : QObject(parent), m_settings(settings), m_runtime(runtime), m_profiles(profiles)
{
}

const ModelProfiles::Profile *SelfTestController::resolveProfile() const
{
    const QString activeId = m_settings.modelId();
    if (!activeId.isEmpty()) {
        if (const ModelProfiles::Profile *match = ModelProfiles::find(m_profiles, activeId))
            return match;
    }
    const QString defaultId = ModelProfiles::defaultIdForRole(m_profiles);
    if (!defaultId.isEmpty()) {
        if (const ModelProfiles::Profile *match = ModelProfiles::find(m_profiles, defaultId))
            return match;
    }
    return m_profiles.isEmpty() ? nullptr : &m_profiles.first();
}

QFuture<SelfTestResult> SelfTestController::runSelfTest()
{
    auto promise = std::make_shared<QFutureInterface<SelfTestResult>>();
    promise->reportStarted();

    const QString task = QString::fromLatin1(SettingsStore::kTaskTranslate);
    m_runtime.ensureConnectionReady(this, task, [this, promise](const ResolvedConnection &conn) {
        if (conn.baseUrl.isEmpty()) {
            SelfTestResult r;
            r.error = conn.error.isEmpty() ? tr("Server not available") : conn.error;
            r.failure = conn.failure == CheckFailure::None ? CheckFailure::Unknown : conn.failure;
            promise->reportResult(std::move(r));
            promise->reportFinished();
            return;
        }
        runSelfTestRequest(conn, promise);
    });
    return promise->future();
}

void SelfTestController::runSelfTestRequest(const ResolvedConnection &conn, std::shared_ptr<QFutureInterface<SelfTestResult>> promise)
{
    const ModelProfiles::Profile *profile = resolveProfile();
    if (!profile) {
        SelfTestResult r;
        r.error = tr("No translation model profile is available");
        r.failure = CheckFailure::Unknown;
        promise->reportResult(std::move(r));
        promise->reportFinished();
        return;
    }

    if (!m_selftestModel || m_modelProfileId != profile->id) {
        m_selftestModel = TranslationModel::create(*profile);
        m_modelProfileId = profile->id;
    }
    if (!m_selftestModel) {
        SelfTestResult r;
        r.error = tr("Translation model profile cannot be initialized: %1").arg(profile->id);
        r.failure = CheckFailure::Unknown;
        promise->reportResult(std::move(r));
        promise->reportFinished();
        return;
    }

    TranslationRequest request;
    request.sourceText = QStringLiteral("Hello");
    request.sourceLang = QStringLiteral("en");
    request.targetLang = QStringLiteral("ru");
    request.modelId = conn.modelId;

    QElapsedTimer elapsed;
    elapsed.start();

    auto *watch = new QFutureWatcher<TranslationResult>(this);
    connect(watch, &QFutureWatcher<TranslationResult>::finished, this, [promise, watch, elapsed, timeoutMs = conn.responseTimeoutMs]() {
        const TranslationResult res = watch->future().resultCount() > 0 ? watch->result() : TranslationResult{false, false, {}, tr("No response")};
        watch->deleteLater();
        SelfTestResult r;
        if (res.ok && !res.text.trimmed().isEmpty()) {
            r.ok = true;
            r.text = res.text;
        } else {
            r.error = res.error.isEmpty() ? tr("Translation failed") : res.error;
            r.failure = (timeoutMs > 0 && elapsed.elapsed() >= timeoutMs) ? CheckFailure::NoAnswer : CheckFailure::RequestRejected;
        }
        promise->reportResult(std::move(r));
        promise->reportFinished();
    });
    watch->setFuture(m_selftestModel->translateStream(request, conn.toConnectionConfig(), nullptr));
}

void SelfTestController::resetSelfTest()
{
    if (m_state == State::Running)
        return;
    m_state = State::Idle;
    m_selftestMessage.clear();
    m_selftestFailure.clear();
    emit selftestFinished();
}

void SelfTestController::retranslate()
{
    if (m_state == State::Running) {
        m_selftestMessage = tr("Running self-test…");
        emit selftestFinished();
    }
}

void SelfTestController::run()
{
    if (m_state == State::Running)
        return;
    m_state = State::Running;
    m_selftestMessage = tr("Running self-test…");
    m_selftestFailure.clear();
    emit selftestFinished();

    auto *watch = new QFutureWatcher<SelfTestResult>(this);
    connect(watch, &QFutureWatcher<SelfTestResult>::finished, this, [this, watch]() {
        const SelfTestResult r = watch->result();
        watch->deleteLater();
        m_state = r.ok ? State::Passed : State::Failed;
        m_selftestMessage = r.ok ? r.text : (r.error.isEmpty() ? tr("Translation failed") : r.error);
        m_selftestFailure = r.ok ? QString() : QString::fromLatin1(checkFailureKey(r.failure));
        if (!r.ok)
            qWarning().noquote() << "[self-test] failed (" << checkFailureKey(r.failure) << "):" << m_selftestMessage;
        emit selftestFinished();
    });
    watch->setFuture(runSelfTest());
}

}  // namespace gladtranslate
