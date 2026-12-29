#include "SourceImageProvider.h"

#include <QMutexLocker>

namespace gladtranslate {

SourceImageProvider::SourceImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

void SourceImageProvider::setImage(const QImage &image)
{
    QMutexLocker lock(&m_mutex);
    m_image = image;
}

QImage SourceImageProvider::requestImage(const QString & /*id*/, QSize *size, const QSize &requestedSize)
{
    QImage copy;
    {
        QMutexLocker lock(&m_mutex);
        copy = m_image;
    }
    if (size)
        *size = copy.size();
    if (!copy.isNull() && requestedSize.isValid() && requestedSize.width() > 0 && requestedSize.height() > 0)
        return copy.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return copy;
}

}  // namespace gladtranslate
