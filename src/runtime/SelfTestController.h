#pragma once

#include <memory>

#include <QFuture>
#include <QFutureInterface>
#include <QList>
#include <QObject>
#include <QString>

#include "core/ModelProfiles.h"
#include "gladllm/CheckFailure.h"
#include "gladllm/ResolvedConnection.h"
#include "models/TranslationModel.h"

namespace gladllm {
class RuntimeController;
}  // namespace gladllm

namespace gladtranslate {

class SettingsStore;

struct SelfTestResult {
    bool ok = false;
    QString text;
    QString error;
    gladllm::CheckFailure failure = gladllm::CheckFailure::None;
};

class SelfTestController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(State state READ state NOTIFY selftestFinished)
    Q_PROPERTY(bool selftestRunning READ selftestRunning NOTIFY selftestFinished)
    Q_PROPERTY(bool selftestOk READ selftestOk NOTIFY selftestFinished)
    Q_PROPERTY(QString selftestMessage READ selftestMessage NOTIFY selftestFinished)
    Q_PROPERTY(QString selftestFailure READ selftestFailure NOTIFY selftestFinished)

public:
    enum class State {
        Idle,
        Running,
        Passed,
        Failed,
    };
    Q_ENUM(State)

    explicit SelfTestController(SettingsStore &settings, gladllm::RuntimeController &runtime, const QList<ModelProfiles::Profile> &profiles = ModelProfiles::instance(), QObject *parent = nullptr);

    QFuture<SelfTestResult> runSelfTest();
    Q_INVOKABLE void run();
    Q_INVOKABLE void runSelfTestQml() { run(); }
    Q_INVOKABLE void resetSelfTest();

    State state() const { return m_state; }
    bool selftestRunning() const { return m_state == State::Running; }
    bool selftestOk() const { return m_state == State::Passed; }
    QString selftestMessage() const { return m_selftestMessage; }
    QString selftestFailure() const { return m_selftestFailure; }

    void retranslate();

signals:
    void selftestFinished();

private:
    const ModelProfiles::Profile *resolveProfile() const;
    void runSelfTestRequest(const gladllm::ResolvedConnection &conn, std::shared_ptr<QFutureInterface<SelfTestResult>> promise);

    SettingsStore &m_settings;
    gladllm::RuntimeController &m_runtime;
    QList<ModelProfiles::Profile> m_profiles;
    std::unique_ptr<TranslationModel> m_selftestModel;
    QString m_modelProfileId;

    State m_state = State::Idle;
    QString m_selftestMessage;
    QString m_selftestFailure;
};

}  // namespace gladtranslate
