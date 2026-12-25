#pragma once

#include <QPointer>
#include <QString>
#include <QStringList>

class QTextDocument;

namespace gladtranslate {

// Mirrors a capped line list into a QTextDocument incrementally: steady-state
// flushes are O(new lines) and full rebuilds are reserved for attach/clear/resume.
class LogDocumentSync
{
public:
    void attach(QTextDocument *doc);
    void apply(const QStringList &lines, int dropped, const QString &header, bool forceFull = false);
    void setPaused(bool paused);

private:
    void rebuild(QTextDocument &doc, const QStringList &lines, const QString &header);

    QPointer<QTextDocument> m_doc;
    int m_inDoc = 0;
    int m_docLines = 0;
    bool m_hasHeader = false;
    QString m_headerText;
    bool m_pendingFull = false;
    bool m_paused = false;
};

}  // namespace gladtranslate
