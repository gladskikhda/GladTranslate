#include "app/ImageEncoder.h"

#include <algorithm>

#include <QBuffer>
#include <QCoreApplication>
#include <QFileInfo>
#include <QImageReader>

namespace gladtranslate {

namespace {

QString trImage(const char *text)
{
    return QCoreApplication::translate("ImageEncoder", text);
}

}  // namespace

bool ImageEncoder::isSupportedImageExtension(const QString &suffix)
{
    const QString ext = suffix.trimmed().toLower();
    return ext == QLatin1String("png") || ext == QLatin1String("jpg") || ext == QLatin1String("jpeg") || ext == QLatin1String("webp") || ext == QLatin1String("bmp");
}

QImage ImageEncoder::loadFromFile(const QString &path, QString &error)
{
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        error = trImage("Unable to open %1: not a regular file.").arg(info.fileName());
        return {};
    }
    if (info.size() > kMaxImageFileBytes) {
        error = trImage("Image %1 is too large (maximum %2 MB).").arg(info.fileName()).arg(kMaxImageFileBytes / (1024 * 1024));
        return {};
    }

    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        const QString reason = reader.errorString().isEmpty() ? trImage("unrecognized image format") : reader.errorString();
        error = trImage("Unable to load image %1: %2").arg(info.fileName(), reason);
        return {};
    }
    error.clear();
    return image;
}

QImage ImageEncoder::prepareForInference(const QImage &image)
{
    if (image.isNull())
        return {};
    const int maxDim = (std::max)(image.width(), image.height());
    if (maxDim <= kMaxImageDimension)
        return image;
    return image.scaled(kMaxImageDimension, kMaxImageDimension, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

QString ImageEncoder::encodeDataUrl(const QImage &image, QString &error)
{
    if (image.isNull()) {
        error = trImage("Image is empty.");
        return {};
    }

    const QImage prepared = prepareForInference(image);

    QByteArray pngBytes;
    {
        QBuffer pngBuffer(&pngBytes);
        if (!pngBuffer.open(QIODevice::WriteOnly) || !prepared.save(&pngBuffer, "PNG")) {
            error = trImage("Failed to encode image as PNG.");
            return {};
        }
    }

    if (pngBytes.size() > kPngFallbackBytes) {
        QByteArray jpegBytes;
        QBuffer jpegBuffer(&jpegBytes);
        const QImage opaque = prepared.hasAlphaChannel() ? prepared.convertToFormat(QImage::Format_RGB32) : prepared;
        if (jpegBuffer.open(QIODevice::WriteOnly) && opaque.save(&jpegBuffer, "JPEG", 90) && !jpegBytes.isEmpty()) {
            error.clear();
            return QStringLiteral("data:image/jpeg;base64,") + QString::fromLatin1(jpegBytes.toBase64());
        }
    }

    error.clear();
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(pngBytes.toBase64());
}

}  // namespace gladtranslate
