#include "runtime/LogDocumentSync.h"

#include <algorithm>

#include <QTextCursor>
#include <QTextDocument>

namespace gladtranslate {

void LogDocumentSync::attach(QTextDocument *doc)
{
    m_doc = doc;
    if (!doc)
        return;
    doc->setUndoRedoEnabled(false);
    m_inDoc = 0;
    m_docLines = 0;
    m_hasHeader = false;
    m_headerText.clear();
    m_pendingFull = true;
}

void LogDocumentSync::apply(const QStringList &lines, int dropped, const QString &header, bool forceFull)
{
    QTextDocument *doc = m_doc.data();
    if (!doc || m_paused)
        return;
    if (forceFull || m_pendingFull) {
        m_pendingFull = false;
        rebuild(*doc, lines, header);
        return;
    }

    if (dropped > 0) {
        QTextCursor cur(doc);
        cur.movePosition(QTextCursor::Start);
        if (m_hasHeader && !cur.movePosition(QTextCursor::NextBlock))
            return;
        int removed = 0;
        for (int moved = 0; moved < dropped; ++moved) {
            if (!cur.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor))
                break;
            ++removed;
        }
        if (removed < dropped) {
            // The owner dropped more lines than the mirror held, so resync from full state.
            rebuild(*doc, lines, header);
            return;
        }
        cur.removeSelectedText();
        m_inDoc = (std::max)(0, m_inDoc - dropped);
        m_docLines = (std::max)(0, m_docLines - dropped);
    }

    const bool wantHeader = !header.isEmpty();
    if (wantHeader != m_hasHeader) {
        QTextCursor cur(doc);
        cur.movePosition(QTextCursor::Start);
        if (wantHeader) {
            if (m_docLines > 0)
                cur.insertBlock();
            cur.insertText(header);
            m_hasHeader = true;
            m_headerText = header;
            ++m_docLines;
        } else {
            if (cur.movePosition(QTextCursor::NextBlock, QTextCursor::KeepAnchor))
                cur.removeSelectedText();
            m_hasHeader = false;
            m_headerText.clear();
            m_docLines = (std::max)(0, m_docLines - 1);
        }
    } else if (wantHeader && m_headerText != header) {
        QTextCursor cur(doc);
        cur.movePosition(QTextCursor::Start);
        cur.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        cur.insertText(header);
        m_headerText = header;
    }

    // A clear empties the mirror without advancing dropped.
    if (lines.size() < m_inDoc) {
        rebuild(*doc, lines, header);
        return;
    }

    if (m_inDoc < lines.size()) {
        QTextCursor cur(doc);
        cur.beginEditBlock();
        cur.movePosition(QTextCursor::End);
        for (qsizetype i = m_inDoc; i < lines.size(); ++i) {
            if (m_docLines > 0)
                cur.insertBlock();
            cur.insertText(lines.at(i));
            ++m_docLines;
        }
        cur.endEditBlock();
    }
    m_inDoc = static_cast<int>(lines.size());
}

void LogDocumentSync::setPaused(bool paused)
{
    if (m_paused == paused)
        return;
    m_paused = paused;
    // Skipped flushes while hidden leave the mirror stale until rebuilt on show.
    if (!paused)
        m_pendingFull = true;
}

void LogDocumentSync::rebuild(QTextDocument &doc, const QStringList &lines, const QString &header)
{
    QString text = lines.join(QLatin1Char('\n'));
    if (!header.isEmpty())
        text = text.isEmpty() ? header : header + QLatin1Char('\n') + text;
    doc.setPlainText(text);
    m_docLines = static_cast<int>(lines.size());
    m_hasHeader = false;
    m_headerText.clear();
    if (!header.isEmpty()) {
        m_hasHeader = true;
        m_headerText = header;
        ++m_docLines;
    }
    m_inDoc = static_cast<int>(lines.size());
}

}  // namespace gladtranslate
