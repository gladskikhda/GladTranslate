#include "runtime/RuntimeLog.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQuickTextDocument>
#include <QTextDocument>
#include <QUrl>

#include "config/SettingsStore.h"
#include "gladllm/LlamaServerProcess.h"
#include "gladllm/RequestJournal.h"
#include "gladllm/RuntimePaths.h"

namespace gladtranslate {

using gladllm::LlamaServerProcess;
using gladllm::RequestJournal;
using gladllm::RuntimePaths;

RuntimeLog::RuntimeLog(SettingsStore &settings, QObject *parent) : QObject(parent), m_settings(settings)
{
    m_flushTimer.setSingleShot(true);
    m_flushTimer.setInterval(200);
    connect(&m_flushTimer, &QTimer::timeout, this, [this]() { flushToView(); });
    connect(&RequestJournal::instance(), &RequestJournal::changed, this, [this]() { flushJournalToView(); });
}

void RuntimeLog::setServer(LlamaServerProcess *server)
{
    if (m_server == server)
        return;
    if (m_server)
        disconnect(m_server, nullptr, this, nullptr);
    m_server = server;
    m_flushTimer.stop();
    m_lines.clear();
    m_pendingDropped = 0;
    if (m_server) {
        m_lines = m_server->ringBuffer(kMaxLines);
        connect(m_server, &LlamaServerProcess::logLineAppended, this, [this](const QString &line) {
            // LlamaServerProcess::appendLine skips blank lines, so an empty line signals clearLog().
            if (line.isEmpty()) {
                m_lines.clear();
                m_pendingDropped = 0;
                m_flushTimer.stop();
                flushToView();
                return;
            }
            m_lines.append(line);
            if (m_lines.size() > kMaxLines) {
                m_pendingDropped += static_cast<int>(m_lines.size() - kMaxLines);
                m_lines.remove(0, m_lines.size() - kMaxLines);
            }
            if (!m_flushTimer.isActive())
                m_flushTimer.start();
        });
        connect(m_server, &QObject::destroyed, this, [this]() {
            m_server = nullptr;
            emit serverLogChanged();
        });
    }
    flushToView();
}

QString RuntimeLog::serverLog() const
{
    return m_lines.join(QLatin1Char('\n'));
}

QString RuntimeLog::journalLog() const
{
    return RequestJournal::instance().lines().join(QLatin1Char('\n'));
}

QString RuntimeLog::combinedLog() const
{
    QString server = serverLog();
    QString journal = journalLog();
    if (server.isEmpty())
        return journal;
    if (journal.isEmpty())
        return server;
    return server + QLatin1String("\n\n") + journal;
}

int RuntimeLog::lineCount() const
{
    return static_cast<int>(m_lines.size());
}

int RuntimeLog::journalLineCount() const
{
    return RequestJournal::instance().count();
}

QString RuntimeLog::serverLogPath() const
{
    return m_server ? m_server->logFilePath() : QString();
}

QString RuntimeLog::serverLogDir() const
{
    if (m_server) {
        const QString fp = m_server->logFilePath();
        if (!fp.isEmpty())
            return QFileInfo(fp).absolutePath();
    }
    const RuntimePaths paths(m_settings.runtimeRootDir(), m_settings.runtimeModelsDir());
    return paths.logsDir();
}

void RuntimeLog::copyServerLog()
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(combinedLog());
}

void RuntimeLog::clearServerLog()
{
    RequestJournal::instance().clear();
    if (m_server) {
        m_server->clearLog();
        m_lines.clear();
        m_pendingDropped = 0;
        flushToView();
        return;
    }
    m_lines.clear();
    m_pendingDropped = 0;
    m_flushTimer.stop();
    flushToView();
}

void RuntimeLog::openServerLogFolder()
{
    const QString dir = serverLogDir();
    if (!dir.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void RuntimeLog::attachLogView(QTextDocument *doc)
{
    m_sync.attach(doc);
    flushToView();
}

void RuntimeLog::attachJournalView(QTextDocument *doc)
{
    m_journalSync.attach(doc);
    flushJournalToView();
}

void RuntimeLog::attachQuickLogView(QQuickTextDocument *view)
{
    attachLogView(view ? view->textDocument() : nullptr);
}

void RuntimeLog::attachQuickJournalView(QQuickTextDocument *view)
{
    attachJournalView(view ? view->textDocument() : nullptr);
}

void RuntimeLog::setLogViewVisible(bool visible)
{
    if (m_viewVisible == visible)
        return;
    m_viewVisible = visible;
    if (visible) {
        m_sync.setPaused(false);
        m_journalSync.setPaused(false);
        flushToView();
        flushJournalToView();
        return;
    }
    m_sync.setPaused(true);
    m_journalSync.setPaused(true);
}

void RuntimeLog::flushToView()
{
    m_sync.apply(m_lines, m_pendingDropped, QString());
    m_pendingDropped = 0;
    emit serverLogChanged();
}

void RuntimeLog::flushJournalToView()
{
    const RequestJournal &journal = RequestJournal::instance();
    const int droppedTotal = journal.droppedLines();
    int dropped = droppedTotal - m_journalDropped;
    if (dropped < 0)
        dropped = 0;
    m_journalDropped = droppedTotal;
    m_journalSync.apply(journal.lines(), dropped, QString());
    emit serverLogChanged();
}

}  // namespace gladtranslate
