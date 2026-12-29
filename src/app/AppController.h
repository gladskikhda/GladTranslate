#pragma once

#include <QElapsedTimer>
#include <QImage>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

#include "app/TranslationController.h"

namespace gladtranslate {

class GlossaryStore;
class RequestProfileStore;
class RuntimeHost;
class SettingsStore;
class UiController;

class AppController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString sourceText READ sourceText WRITE setSourceText NOTIFY sourceTextChanged)
    Q_PROPERTY(QString targetText READ targetText WRITE setTargetText NOTIFY targetTextChanged)
    Q_PROPERTY(bool hasTargetText READ hasTargetText NOTIFY hasTargetTextChanged)
    Q_PROPERTY(bool hasTranslatableSource READ hasTranslatableSource NOTIFY hasTranslatableSourceChanged)
    Q_PROPERTY(QString sourceFileName READ sourceFileName NOTIFY sourceFileNameChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(int currentChunk READ currentChunk NOTIFY progressChanged)
    Q_PROPERTY(int totalChunks READ totalChunks NOTIFY progressChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(qint64 elapsedMs READ elapsedMs NOTIFY elapsedMsChanged)
    Q_PROPERTY(int sourceCharCount READ sourceCharCount NOTIFY sourceTextChanged)
    Q_PROPERTY(int sourceEstimatedTokens READ sourceEstimatedTokens NOTIFY sourceTextChanged)

    Q_PROPERTY(QString activeModelId READ activeModelId NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QString activeModelTitle READ activeModelTitle NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QVariantList installedModels READ installedModels NOTIFY installedModelsChanged)
    Q_PROPERTY(int activeInstalledModelIndex READ activeInstalledModelIndex NOTIFY installedModelsChanged)
    Q_PROPERTY(QVariantList sourceLanguages READ sourceLanguages NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QVariantList targetLanguages READ targetLanguages NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QString sourceLang READ sourceLang WRITE setSourceLang NOTIFY sourceLangChanged)
    Q_PROPERTY(QString targetLang READ targetLang WRITE setTargetLang NOTIFY targetLangChanged)
    Q_PROPERTY(bool canSwapLanguages READ canSwapLanguages NOTIFY canSwapLanguagesChanged)

    Q_PROPERTY(bool stylesSupported READ stylesSupported NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QVariantList styles READ styles NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QString styleId READ styleId WRITE setStyleId NOTIFY styleIdChanged)

    Q_PROPERTY(bool glossarySupported READ glossarySupported NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(QString glossaryId READ glossaryId WRITE setGlossaryId NOTIFY glossaryIdChanged)

    Q_PROPERTY(bool visionSupported READ visionSupported NOTIFY modelCapabilitiesChanged)
    Q_PROPERTY(bool hasSourceImage READ hasSourceImage NOTIFY sourceImageChanged)
    Q_PROPERTY(QString sourceImageUrl READ sourceImageUrl NOTIFY sourceImageChanged)
    Q_PROPERTY(int sourceImageWidth READ sourceImageWidth NOTIFY sourceImageChanged)
    Q_PROPERTY(int sourceImageHeight READ sourceImageHeight NOTIFY sourceImageChanged)
    Q_PROPERTY(QString sourceImageLabel READ sourceImageLabel NOTIFY sourceImageChanged)
    Q_PROPERTY(bool imageUnsupportedByActiveModel READ imageUnsupportedByActiveModel NOTIFY imageUnsupportedChanged)

public:
    AppController(SettingsStore &settings, RuntimeHost &runtime, RequestProfileStore &requestProfiles, GlossaryStore &glossaryStore, UiController &ui, QObject *parent = nullptr);
    ~AppController() override;

    QString sourceText() const { return m_sourceText; }
    void setSourceText(const QString &text);
    QString targetText() const { return m_targetText; }
    void setTargetText(const QString &text);
    bool hasTargetText() const { return m_hasTargetText; }
    bool hasTranslatableSource() const { return m_hasTranslatableSource; }
    QString sourceFileName() const { return m_sourceFileName; }
    bool busy() const { return m_busy; }
    int currentChunk() const { return m_currentChunk; }
    int totalChunks() const { return m_totalChunks; }
    QString statusMessage() const { return m_statusMessage; }
    QString errorMessage() const { return m_errorMessage; }
    qint64 elapsedMs() const { return m_elapsedMs; }
    int sourceCharCount() const { return static_cast<int>(m_sourceText.size()); }
    int sourceEstimatedTokens() const;

    QString activeModelId() const { return m_activeModelId; }
    QString activeModelTitle() const { return m_activeModelTitle; }
    QVariantList installedModels() const { return m_installedModels; }
    int activeInstalledModelIndex() const { return m_activeInstalledModelIndex; }
    QVariantList sourceLanguages() const { return m_sourceLanguages; }
    QVariantList targetLanguages() const { return m_targetLanguages; }
    QString sourceLang() const { return m_sourceLang; }
    void setSourceLang(const QString &code);
    QString targetLang() const { return m_targetLang; }
    void setTargetLang(const QString &code);
    bool canSwapLanguages() const { return m_canSwapLanguages; }

    bool stylesSupported() const { return m_stylesSupported; }
    QVariantList styles() const { return m_styles; }
    QString styleId() const { return m_styleId; }
    void setStyleId(const QString &id);

    bool glossarySupported() const { return m_glossarySupported; }
    QString glossaryId() const { return m_glossarySupported ? m_glossaryId : QString(); }
    void setGlossaryId(const QString &id);

    bool visionSupported() const { return m_visionSupported; }
    bool hasSourceImage() const { return m_hasSourceImage; }
    QString sourceImageUrl() const;
    int sourceImageWidth() const { return m_hasSourceImage ? m_sourceImage.width() : 0; }
    int sourceImageHeight() const { return m_hasSourceImage ? m_sourceImage.height() : 0; }
    QString sourceImageLabel() const { return m_sourceImageLabel; }
    bool imageUnsupportedByActiveModel() const { return m_imageUnsupportedByActiveModel; }

    Q_INVOKABLE bool clipboardHasImage() const;
    Q_INVOKABLE bool pasteImageFromClipboard();

    Q_INVOKABLE void translate();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void swapLanguages();
    Q_INVOKABLE void openFile(const QUrl &url);
    Q_INVOKABLE void saveTranslation(const QUrl &url);
    Q_INVOKABLE void clearSource();
    Q_INVOKABLE void copyTranslation();
    Q_INVOKABLE void pasteSource();
    Q_INVOKABLE void selectInstalledModel(const QString &key, const QString &quantId);
    Q_INVOKABLE QString openModelsFolder() const;
    void retranslate();

signals:
    void sourceTextChanged();
    void targetTextChanged();
    void hasTargetTextChanged();
    void hasTranslatableSourceChanged();
    void targetTextDelta(const QString &delta);
    void sourceFileNameChanged();
    void busyChanged();
    void progressChanged();
    void statusMessageChanged();
    void errorMessageChanged();
    void elapsedMsChanged();
    void modelCapabilitiesChanged();
    void installedModelsChanged();
    void sourceLangChanged();
    void targetLangChanged();
    void canSwapLanguagesChanged();
    void styleIdChanged();
    void glossaryIdChanged();
    void sourceImageChanged();
    void sourceImageUpdated(const QImage &image);
    void imageUnsupportedChanged();

private:
    const ModelProfiles::Profile *resolveActiveProfile() const;
    void recomputeCapabilities();
    void recomputeInstalledModels();
    void setErrorMessage(const QString &message);
    void setStatusMessage(const QString &message);
    void setBusy(bool busy);
    void updateElapsed();
    void syncTargetEmptyState();
    void syncSourceTranslatableState();
    void syncImageUnsupportedState();
    void setSourceImage(const QImage &image, const QString &label, bool fromClipboard);
    void clearSourceImage();
    static QString localPathFromUrl(const QUrl &url);

    SettingsStore &m_settings;
    RuntimeHost &m_runtime;
    UiController &m_ui;

    QString m_sourceText;
    QString m_targetText;
    bool m_hasTargetText = false;
    bool m_hasTranslatableSource = false;
    QString m_sourceFileName;
    bool m_busy = false;
    int m_currentChunk = 0;
    int m_totalChunks = 0;
    QString m_statusMessage;
    QString m_errorMessage;
    qint64 m_elapsedMs = 0;
    QElapsedTimer m_elapsedTimer;
    QTimer m_elapsedTick;

    QString m_activeModelId;
    QString m_activeModelTitle;
    QVariantList m_installedModels;
    int m_activeInstalledModelIndex = -1;
    QVariantList m_sourceLanguages;
    QVariantList m_targetLanguages;
    QString m_sourceLang;
    QString m_targetLang;
    bool m_canSwapLanguages = false;
    bool m_stylesSupported = false;
    QVariantList m_styles;
    QString m_styleId;
    bool m_glossarySupported = false;
    QString m_glossaryId;
    bool m_visionSupported = false;
    QImage m_sourceImage;
    bool m_hasSourceImage = false;
    QString m_sourceImageLabel;
    bool m_sourceImageFromClipboard = false;
    quint64 m_sourceImageRevision = 0;
    bool m_imageUnsupportedByActiveModel = false;
    QString m_cachedCapsModelId;
    QString m_cachedCapsUiLang;
    QString m_cachedCapsTargetSourceLang;
    QString m_cachedCapsStyleTargetLang;
    bool m_recomputing = false;
    // Declared last so it tears down before sibling state and timers.
    TranslationController m_translator;
};

}  // namespace gladtranslate
