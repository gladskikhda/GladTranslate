#include "runtime/RuntimeLog.h"

#include <QQuickTextDocument>

namespace gladtranslate {

RuntimeLog::RuntimeLog(gladllm::RuntimeSettings &settings, QObject *parent) : gladllm::RuntimeLog(settings, parent) {}

void RuntimeLog::attachQuickLogView(QQuickTextDocument *view)
{
    attachLogView(view ? view->textDocument() : nullptr);
}

void RuntimeLog::attachQuickJournalView(QQuickTextDocument *view)
{
    attachJournalView(view ? view->textDocument() : nullptr);
}

}  // namespace gladtranslate
