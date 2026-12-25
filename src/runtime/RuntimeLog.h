#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include "runtime/LogDocumentSync.h"

class QQuickTextDocument;
class QTextDocument;

namespace gladllm {
class LlamaServerProcess;
}  // namespace gladllm

namespace gladtranslate {

class SettingsStore;

class RuntimeLog : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int lineCount READ lineCount NOTIFY serverLogChanged)
    Q_PROPERTY(int journalLineCount READ journalLineCount NOTIFY serverLogChanged)

public:
    explicit RuntimeLog(SettingsStore &settings, QObject *parent = nullptr);

    Q_INVOKABLE QString serverLog() const;
    Q_INVOKABLE QString journalLog() const;
    Q_INVOKABLE QString combinedLog() const;
    int lineCount() const;
    Q_INVOKABLE int journalLineCount() const;

    Q_INVOKABLE QString serverLogPath() const;
    Q_INVOKABLE QString serverLogDir() const;
    Q_INVOKABLE void copyServerLog();
    Q_INVOKABLE void clearServerLog();
    Q_INVOKABLE void openServerLogFolder();
    Q_INVOKABLE void attachLogView(QTextDocument *doc);
    Q_INVOKABLE void attachJournalView(QTextDocument *doc);
    Q_INVOKABLE void attachQuickLogView(QQuickTextDocument *view);
    Q_INVOKABLE void attachQuickJournalView(QQuickTextDocument *view);
    Q_INVOKABLE void setLogViewVisible(bool visible);

    void setServer(gladllm::LlamaServerProcess *server);

signals:
    void serverLogChanged();

private:
    static constexpr int kMaxLines = 2000;

    void flushToView();
    void flushJournalToView();

    SettingsStore &m_settings;
    gladllm::LlamaServerProcess *m_server = nullptr;
    QTimer m_flushTimer;
    QStringList m_lines;
    int m_pendingDropped = 0;
    int m_journalDropped = 0;
    bool m_viewVisible = false;
    LogDocumentSync m_sync;
    LogDocumentSync m_journalSync;
};

}  // namespace gladtranslate
