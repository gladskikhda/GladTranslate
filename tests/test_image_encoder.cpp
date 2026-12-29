#include <QBuffer>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QtTest>

#include "app/ImageEncoder.h"

using gladtranslate::ImageEncoder;

class TestImageEncoder : public QObject
{
    Q_OBJECT

private slots:
    void recognizesSupportedExtensions()
    {
        QVERIFY(ImageEncoder::isSupportedImageExtension(QStringLiteral("png")));
        QVERIFY(ImageEncoder::isSupportedImageExtension(QStringLiteral("JPG")));
        QVERIFY(ImageEncoder::isSupportedImageExtension(QStringLiteral("jpeg")));
        QVERIFY(ImageEncoder::isSupportedImageExtension(QStringLiteral("webp")));
        QVERIFY(ImageEncoder::isSupportedImageExtension(QStringLiteral("bmp")));
        QVERIFY(!ImageEncoder::isSupportedImageExtension(QStringLiteral("txt")));
        QVERIFY(!ImageEncoder::isSupportedImageExtension(QStringLiteral("md")));
        QVERIFY(!ImageEncoder::isSupportedImageExtension(QStringLiteral("pdf")));
        QVERIFY(!ImageEncoder::isSupportedImageExtension(QStringLiteral("gif")));
    }

    void loadsValidPngAndRejectsCorruptOrOversized()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString goodPath = dir.filePath(QStringLiteral("sample.png"));
        QImage sample(64, 48, QImage::Format_RGB32);
        sample.fill(Qt::white);
        QVERIFY(sample.save(goodPath, "PNG"));

        QString error;
        const QImage loaded = ImageEncoder::loadFromFile(goodPath, error);
        QVERIFY2(!loaded.isNull(), qPrintable(error));
        QVERIFY(error.isEmpty());
        QCOMPARE(loaded.width(), 64);
        QCOMPARE(loaded.height(), 48);

        const QString corruptPath = dir.filePath(QStringLiteral("corrupt.png"));
        QFile corruptFile(corruptPath);
        QVERIFY(corruptFile.open(QIODevice::WriteOnly));
        corruptFile.write("not a valid png image");
        corruptFile.close();

        error.clear();
        QVERIFY(ImageEncoder::loadFromFile(corruptPath, error).isNull());
        QVERIFY(!error.isEmpty());

        const QString hugePath = dir.filePath(QStringLiteral("huge.png"));
        QFile hugeFile(hugePath);
        QVERIFY(hugeFile.open(QIODevice::WriteOnly));
        QVERIFY(hugeFile.resize(ImageEncoder::kMaxImageFileBytes + 1));
        hugeFile.close();

        error.clear();
        QVERIFY(ImageEncoder::loadFromFile(hugePath, error).isNull());
        QVERIFY(!error.isEmpty());
    }

    void downscalesOversizedImageAndEncodesDataUrl()
    {
        QImage wide(4000, 2000, QImage::Format_RGB32);
        wide.fill(Qt::darkBlue);

        const QImage prepared = ImageEncoder::prepareForInference(wide);
        QCOMPARE(prepared.width(), 2048);
        QCOMPARE(prepared.height(), 1024);

        QString error;
        const QString dataUrl = ImageEncoder::encodeDataUrl(wide, error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QVERIFY(dataUrl.startsWith(QStringLiteral("data:image/png;base64,")));

        const QByteArray encoded = dataUrl.mid(QStringLiteral("data:image/png;base64,").size()).toLatin1();
        const QByteArray bytes = QByteArray::fromBase64(encoded);
        QImage decoded;
        QVERIFY(decoded.loadFromData(bytes, "PNG"));
        QCOMPARE(decoded.width(), 2048);
        QCOMPARE(decoded.height(), 1024);
    }

    void fallsBackToJpegWhenPngExceedsThreshold()
    {
        QImage noisy(2048, 2048, QImage::Format_RGB32);
        quint32 state = 0x12345678u;
        for (int y = 0; y < noisy.height(); ++y) {
            auto *row = reinterpret_cast<QRgb *>(noisy.scanLine(y));
            for (int x = 0; x < noisy.width(); ++x) {
                state = state * 1664525u + 1013904223u;
                const int r = static_cast<int>((state >> 24) & 0xFFu);
                const int g = static_cast<int>((state >> 16) & 0xFFu);
                const int b = static_cast<int>((state >> 8) & 0xFFu);
                row[x] = qRgb(r, g, b);
            }
        }

        QString error;
        const QString dataUrl = ImageEncoder::encodeDataUrl(noisy, error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QVERIFY(dataUrl.startsWith(QStringLiteral("data:image/jpeg;base64,")));
    }
};

QTEST_MAIN(TestImageEncoder)
#include "test_image_encoder.moc"
