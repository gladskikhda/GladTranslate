#pragma once

#include "gladllm/RuntimeLog.h"

class QQuickTextDocument;

namespace gladtranslate {

class RuntimeLog : public gladllm::RuntimeLog
{
    Q_OBJECT

public:
    explicit RuntimeLog(gladllm::RuntimeSettings &settings, QObject *parent = nullptr);

    Q_INVOKABLE void attachQuickLogView(QQuickTextDocument *view);
    Q_INVOKABLE void attachQuickJournalView(QQuickTextDocument *view);
};

}  // namespace gladtranslate
