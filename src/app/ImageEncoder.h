#pragma once

#include <QImage>
#include <QString>

namespace gladtranslate {

class ImageEncoder
{
public:
    static constexpr qint64 kMaxImageFileBytes = 20 * 1024 * 1024;
    static constexpr int kMaxImageDimension = 2048;
    static constexpr qint64 kPngFallbackBytes = 2 * 1024 * 1024;

    static bool isSupportedImageExtension(const QString &suffix);
    static QImage loadFromFile(const QString &path, QString &error);
    static QImage prepareForInference(const QImage &image);
    static QString encodeDataUrl(const QImage &image, QString &error);
};

}  // namespace gladtranslate
