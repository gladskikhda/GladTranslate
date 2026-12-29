#pragma once

#include <QImage>
#include <QMutex>
#include <QQuickImageProvider>
#include <QSize>
#include <QString>

namespace gladtranslate {

class SourceImageProvider final : public QQuickImageProvider
{
public:
    SourceImageProvider();

    void setImage(const QImage &image);
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    QMutex m_mutex;
    QImage m_image;
};

}  // namespace gladtranslate
