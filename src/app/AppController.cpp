#include "app/AppController.h"

#include <algorithm>

#include <QClipboard>
#include <QCollator>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QMimeData>
#include <QSaveFile>
#include <QVariantMap>

#include "app/ImageEncoder.h"
#include "app/UiController.h"
#include "config/GlossaryStore.h"
#include "config/RequestProfileStore.h"
#include "config/SettingsStore.h"
#include "core/LanguageCatalog.h"
#include "core/TextChunker.h"
#include "gladllm/ModelInstaller.h"
#include "gladllm/ModelQuantModel.h"
#include "gladllm/RuntimePaths.h"
#include "runtime/RuntimeHost.h"

namespace gladtranslate {

namespace {

constexpr int kElapsedTickMs = 100;
constexpr qint64 kMaxSourceFileBytes = 10 * 1024 * 1024;

QString styleLabel(const ModelProfiles::StylePreset &preset, const QString &uiLang)
{
    if (uiLang == QLatin1String("ru") && !preset.titleRu.isEmpty())
        return preset.titleRu;
    if (!preset.titleEn.isEmpty())
        return preset.titleEn;
    return preset.id;
}

QString languageLabel(const QString &code, const QString &uiLang)
{
    if (code == QLatin1String("auto"))
        return AppController::tr("Auto-detect");
    return LanguageCatalog::nameFor(code, uiLang);
}

QVariantList buildSortedLanguageList(const QStringList &codes, const QString &uiLang)
{
    QVariantList result;
    result.reserve(codes.size());

    bool hasAuto = false;
    QStringList sortable;
    sortable.reserve(codes.size());
    for (const QString &code : codes) {
        if (code == QLatin1String("auto"))
            hasAuto = true;
        else
            sortable.append(code);
    }

    const QLocale locale(uiLang.startsWith(QLatin1String("ru"), Qt::CaseInsensitive) ? QLocale::Russian : QLocale::English);
    QCollator collator(locale);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    struct SortEntry {
        QString code;
        QString label;
        QString enName;
        QString ruName;
        QCollatorSortKey sortKey;
    };
    QList<SortEntry> entries;
    entries.reserve(sortable.size());
    for (const QString &code : sortable) {
        const QString label = languageLabel(code, uiLang);
        entries.append(SortEntry{
            code,
            label,
            LanguageCatalog::englishNameFor(code),
            LanguageCatalog::russianNameFor(code),
            collator.sortKey(label),
        });
    }

    std::sort(entries.begin(), entries.end(), [](const SortEntry &a, const SortEntry &b) {
        const int cmp = a.sortKey.compare(b.sortKey);
        if (cmp != 0)
            return cmp < 0;
        return a.code < b.code;
    });

    if (hasAuto) {
        const QString autoLabel = languageLabel(QStringLiteral("auto"), uiLang);
        result.append(QVariantMap{
            {QStringLiteral("code"), QStringLiteral("auto")},
            {QStringLiteral("label"), autoLabel},
            {QStringLiteral("englishName"), QStringLiteral("Auto-detect")},
            {QStringLiteral("russianName"), QStringLiteral("Автоопределение")},
            {QStringLiteral("searchText"), QStringLiteral("%1 auto-detect автоопределение auto").arg(autoLabel).toLower()},
        });
    }
    for (const SortEntry &entry : entries) {
        const QString searchText = QStringLiteral("%1 %2 %3 %4").arg(entry.label, entry.enName, entry.ruName, entry.code).toLower();
        result.append(QVariantMap{
            {QStringLiteral("code"), entry.code},
            {QStringLiteral("label"), entry.label},
            {QStringLiteral("englishName"), entry.enName},
            {QStringLiteral("russianName"), entry.ruName},
            {QStringLiteral("searchText"), searchText},
        });
    }
    return result;
}

QVariantMap makeAutoLanguageItem(const QString &uiLang)
{
    const QString autoLabel = languageLabel(QStringLiteral("auto"), uiLang);
    return QVariantMap{
        {QStringLiteral("code"), QStringLiteral("auto")},
        {QStringLiteral("label"), autoLabel},
        {QStringLiteral("englishName"), QStringLiteral("Auto-detect")},
        {QStringLiteral("russianName"), QStringLiteral("Автоопределение")},
        {QStringLiteral("searchText"), QStringLiteral("%1 auto-detect автоопределение auto").arg(autoLabel).toLower()},
    };
}

QString pickSourceLang(const QString &current, const QStringList &codes, bool autoDetect)
{
    if (codes.contains(current))
        return current;
    if (autoDetect && codes.contains(QStringLiteral("auto")))
        return QStringLiteral("auto");
    if (codes.contains(QStringLiteral("en")))
        return QStringLiteral("en");
    return codes.isEmpty() ? QString() : codes.first();
}

QString pickTargetLang(const QString &current, const QString &sourceLang, const QStringList &codes)
{
    if (codes.contains(current) && current != sourceLang)
        return current;
    if (codes.contains(QStringLiteral("ru")) && sourceLang != QLatin1String("ru"))
        return QStringLiteral("ru");
    for (const QString &code : codes) {
        if (code != sourceLang)
            return code;
    }
    return codes.isEmpty() ? QString() : codes.first();
}

}  // namespace

AppController::AppController(SettingsStore &settings, RuntimeHost &runtime, RequestProfileStore &requestProfiles, GlossaryStore &glossaryStore, UiController &ui, QObject *parent)
    : QObject(parent), m_settings(settings), m_runtime(runtime), m_ui(ui), m_translator(runtime, requestProfiles, glossaryStore, this)
{
    m_sourceLang = m_settings.sourceLang();
    m_targetLang = m_settings.targetLang();
    m_styleId = m_settings.styleId();
    m_glossaryId = m_settings.glossaryId();

    m_elapsedTick.setInterval(kElapsedTickMs);
    connect(&m_elapsedTick, &QTimer::timeout, this, &AppController::updateElapsed);

    connect(&m_settings, &SettingsStore::modelIdChanged, this, &AppController::recomputeCapabilities);
    connect(&m_settings, &SettingsStore::connectionModeChanged, this, &AppController::recomputeCapabilities);
    connect(&m_settings, &SettingsStore::taskRuntimeModesChanged, this, &AppController::recomputeCapabilities);
    connect(&m_settings, &SettingsStore::connectionModeChanged, this, &AppController::recomputeInstalledModels);
    connect(&m_settings, &SettingsStore::taskRuntimeModesChanged, this, &AppController::recomputeInstalledModels);
    connect(&m_runtime.modelInstaller(), &gladllm::ModelInstaller::installedChanged, this, &AppController::recomputeInstalledModels);
    connect(&m_settings, &SettingsStore::sourceLangChanged, this, [this]() {
        if (!m_recomputing)
            recomputeCapabilities();
    });
    connect(&m_settings, &SettingsStore::targetLangChanged, this, [this]() {
        if (!m_recomputing)
            recomputeCapabilities();
    });
    connect(&m_settings, &SettingsStore::styleIdChanged, this, [this]() {
        if (!m_recomputing)
            recomputeCapabilities();
    });
    connect(&m_settings, &SettingsStore::glossaryIdChanged, this, [this]() {
        if (m_glossaryId != m_settings.glossaryId()) {
            m_glossaryId = m_settings.glossaryId();
            emit glossaryIdChanged();
        }
    });
    connect(&m_ui, &UiController::languageChanged, this, &AppController::recomputeCapabilities);

    connect(&m_translator, &TranslationController::chunkProgress, this, [this](int current, int total) {
        m_currentChunk = current;
        m_totalChunks = total;
        emit progressChanged();
        setStatusMessage(total > 1 ? tr("Translating chunk %1 of %2…").arg(current).arg(total) : tr("Translating…"));
    });
    connect(&m_translator, &TranslationController::deltaReceived, this, [this](const QString &delta) {
        if (delta.isEmpty())
            return;
        m_targetText += delta;
        syncTargetEmptyState();
        emit targetTextDelta(delta);
        emit targetTextChanged();
    });
    connect(&m_translator, &TranslationController::chunkFinished, this, [this](const QString &trailingSeparator) {
        if (!trailingSeparator.isEmpty()) {
            m_targetText += trailingSeparator;
            syncTargetEmptyState();
            emit targetTextDelta(trailingSeparator);
            emit targetTextChanged();
        }
    });
    connect(&m_translator, &TranslationController::finished, this, [this](bool ok, bool cancelled, const QString &error) {
        m_elapsedTick.stop();
        updateElapsed();
        setBusy(false);
        if (cancelled) {
            setStatusMessage(tr("Stopped"));
        } else if (ok) {
            setStatusMessage(tr("Done"));
        } else {
            setErrorMessage(error.isEmpty() ? tr("Translation failed") : error);
            setStatusMessage(tr("Failed"));
        }
    });

    recomputeCapabilities();
    recomputeInstalledModels();
}

AppController::~AppController()
{
    disconnect(&m_translator, nullptr, this, nullptr);
    m_translator.stop();
}

void AppController::setSourceText(const QString &text)
{
    if (m_sourceText == text)
        return;
    m_sourceText = text;
    syncSourceTranslatableState();
    emit sourceTextChanged();
}

void AppController::setTargetText(const QString &text)
{
    if (m_targetText == text)
        return;
    m_targetText = text;
    syncTargetEmptyState();
    emit targetTextChanged();
}

int AppController::sourceEstimatedTokens() const
{
    return TextChunker::estimateTokens(m_sourceText);
}

void AppController::setSourceLang(const QString &code)
{
    if (m_sourceLang == code)
        return;
    m_recomputing = true;
    m_settings.setSourceLang(code);
    m_recomputing = false;
    recomputeCapabilities();
}

void AppController::setTargetLang(const QString &code)
{
    if (m_targetLang == code)
        return;
    m_recomputing = true;
    m_settings.setTargetLang(code);
    m_recomputing = false;
    recomputeCapabilities();
}

void AppController::setStyleId(const QString &id)
{
    if (m_styleId == id)
        return;
    m_recomputing = true;
    m_settings.setStyleId(id);
    m_recomputing = false;
    recomputeCapabilities();
}

void AppController::setGlossaryId(const QString &id)
{
    if (m_glossaryId == id)
        return;
    m_glossaryId = id;
    m_settings.setGlossaryId(id);
    emit glossaryIdChanged();
}

void AppController::translate()
{
    if (m_busy)
        return;

    QString imageDataUrl;
    if (m_hasSourceImage) {
        if (!m_visionSupported) {
            setErrorMessage(tr("The active model (%1) does not support image translation.").arg(m_activeModelTitle));
            return;
        }
        QString encodeError;
        imageDataUrl = ImageEncoder::encodeDataUrl(m_sourceImage, encodeError);
        if (imageDataUrl.isEmpty()) {
            setErrorMessage(encodeError);
            return;
        }
    } else if (m_sourceText.trimmed().isEmpty()) {
        setErrorMessage(tr("Enter text to translate"));
        return;
    }

    setErrorMessage(QString());
    m_targetText.clear();
    syncTargetEmptyState();
    emit targetTextChanged();
    m_currentChunk = 0;
    m_totalChunks = 0;
    emit progressChanged();
    m_elapsedMs = 0;
    emit elapsedMsChanged();
    m_elapsedTimer.start();
    m_elapsedTick.start();
    setBusy(true);
    setStatusMessage(tr("Starting translation…"));

    TranslationController::Job job;
    job.sourceText = m_hasSourceImage ? QString() : m_sourceText;
    job.imageDataUrl = std::move(imageDataUrl);
    job.sourceLang = m_sourceLang;
    job.targetLang = m_targetLang;
    job.styleId = m_stylesSupported ? m_styleId : QString();
    job.glossaryId = m_glossarySupported ? m_glossaryId : QString();
    job.modelId = m_activeModelId;
    m_translator.start(job);
}

void AppController::stop()
{
    if (!m_busy)
        return;
    m_translator.stop();
}

void AppController::swapLanguages()
{
    if (!m_canSwapLanguages)
        return;
    const QString oldSource = m_sourceLang;
    const QString oldTarget = m_targetLang;
    m_recomputing = true;
    m_settings.setSourceLang(oldTarget);
    m_settings.setTargetLang(oldSource);
    m_recomputing = false;
    recomputeCapabilities();
}

void AppController::openFile(const QUrl &url)
{
    if (m_busy)
        return;

    const QString path = localPathFromUrl(url);
    if (path.isEmpty())
        return;

    const QFileInfo info(path);
    const QString ext = info.suffix().toLower();
    if (ImageEncoder::isSupportedImageExtension(ext)) {
        if (!m_visionSupported) {
            setErrorMessage(tr("The active model (%1) does not support image translation.").arg(m_activeModelTitle));
            return;
        }
        QString loadError;
        const QImage image = ImageEncoder::loadFromFile(path, loadError);
        if (image.isNull()) {
            setErrorMessage(loadError);
            return;
        }
        setErrorMessage(QString());
        setSourceImage(image, info.fileName(), false);
        return;
    }

    if (ext != QLatin1String("txt") && ext != QLatin1String("md")) {
        setErrorMessage(m_visionSupported ? tr("Unsupported file type: .%1. Supported formats: .txt, .md, .png, .jpg, .jpeg, .webp, .bmp.").arg(ext)
                                          : tr("Unsupported file type: .%1. Only .txt and .md files are supported.").arg(ext));
        return;
    }
    if (!info.exists() || !info.isFile()) {
        setErrorMessage(tr("Unable to open %1: not a regular file.").arg(info.fileName()));
        return;
    }
    if (info.size() > kMaxSourceFileBytes) {
        setErrorMessage(tr("File %1 is too large (maximum %2 MB).").arg(info.fileName()).arg(kMaxSourceFileBytes / (1024 * 1024)));
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setErrorMessage(tr("Unable to open %1: %2").arg(info.fileName(), file.errorString()));
        return;
    }

    const QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        setErrorMessage(tr("Unable to read %1: %2").arg(info.fileName(), file.errorString()));
        return;
    }

    setErrorMessage(QString());
    clearSourceImage();
    m_sourceFileName = info.fileName();
    emit sourceFileNameChanged();
    setSourceText(QString::fromUtf8(bytes));
}

void AppController::saveTranslation(const QUrl &url)
{
    const QString path = localPathFromUrl(url);
    if (path.isEmpty())
        return;

    const QFileInfo info(path);
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setErrorMessage(tr("Unable to save %1: %2").arg(info.fileName(), file.errorString()));
        return;
    }

    const QByteArray bytes = m_targetText.toUtf8();
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        setErrorMessage(tr("Unable to save %1: %2").arg(info.fileName(), file.errorString()));
        return;
    }

    setErrorMessage(QString());
    setStatusMessage(tr("Saved to %1").arg(info.fileName()));
}

void AppController::clearSource()
{
    if (!m_sourceFileName.isEmpty()) {
        m_sourceFileName.clear();
        emit sourceFileNameChanged();
    }
    clearSourceImage();
    setSourceText(QString());
}

void AppController::copyTranslation()
{
    if (QClipboard *cb = QGuiApplication::clipboard())
        cb->setText(m_targetText);
}

QString AppController::sourceImageUrl() const
{
    return m_hasSourceImage ? QStringLiteral("image://source/current?%1").arg(m_sourceImageRevision) : QString();
}

bool AppController::clipboardHasImage() const
{
    const QClipboard *cb = QGuiApplication::clipboard();
    const QMimeData *mime = cb ? cb->mimeData() : nullptr;
    return mime && mime->hasImage();
}

bool AppController::pasteImageFromClipboard()
{
    if (m_busy)
        return false;
    const QClipboard *cb = QGuiApplication::clipboard();
    const QMimeData *mime = cb ? cb->mimeData() : nullptr;
    if (!mime || !mime->hasImage())
        return false;

    const QImage image = cb->image();
    if (image.isNull())
        return false;

    if (m_visionSupported) {
        setErrorMessage(QString());
        setSourceImage(image, tr("Clipboard image"), true);
        return true;
    }

    if (!mime->hasText() || cb->text().isEmpty()) {
        setErrorMessage(tr("The active model (%1) does not support image translation.").arg(m_activeModelTitle));
        return true;
    }
    return false;
}

void AppController::pasteSource()
{
    if (m_busy)
        return;
    if (pasteImageFromClipboard())
        return;
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        clearSourceImage();
        setSourceText(cb->text());
    }
}

void AppController::selectInstalledModel(const QString &key, const QString &quantId)
{
    const QString task = QString::fromLatin1(SettingsStore::kTaskTranslate);
    if (m_busy || !m_settings.isManagedRole(task) || key.isEmpty() || quantId.isEmpty())
        return;

    auto *quantModel = qobject_cast<gladllm::ModelQuantModel *>(m_runtime.modelInstaller().quantModel(task));
    if (!quantModel || quantModel->entryIndexFor(key, quantId) < 0)
        return;

    m_runtime.modelInstaller().applyTaskChoices({
        QVariantMap{
            {QStringLiteral("task"), task},
            {QStringLiteral("key"), key},
            {QStringLiteral("quantId"), quantId},
        },
    });
    if (ModelProfiles::find(m_runtime.profiles(), key) && m_settings.modelId() != key) {
        m_settings.setModelId(key);
        m_settings.setRequestProfileId(key);
        m_settings.forceSave();
    }
}

QString AppController::openModelsFolder() const
{
    const QString dir = gladllm::RuntimePaths(m_settings.runtimeRootDir(), m_settings.runtimeModelsDir()).modelsDir();
    if (dir.isEmpty())
        return tr("Models folder is not configured.");
    QDir().mkpath(dir);
    if (!QDir(dir).exists())
        return tr("Models folder not found: %1").arg(dir);
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir)))
        return tr("Could not open models folder: %1").arg(dir);
    return QString();
}

void AppController::retranslate()
{
    m_cachedCapsModelId.clear();
    m_cachedCapsUiLang.clear();
    m_cachedCapsTargetSourceLang.clear();
    m_cachedCapsStyleTargetLang.clear();
    if (m_hasSourceImage && m_sourceImageFromClipboard) {
        m_sourceImageLabel = tr("Clipboard image");
        emit sourceImageChanged();
    }
    recomputeCapabilities();
    recomputeInstalledModels();
}

const ModelProfiles::Profile *AppController::resolveActiveProfile() const
{
    const QList<ModelProfiles::Profile> &profiles = m_runtime.profiles();
    const bool managed = m_settings.isManagedRole(QString::fromLatin1(SettingsStore::kTaskTranslate));
    if (const ModelProfiles::Profile *resolved = ModelProfiles::resolveForMode(profiles, m_settings.modelId(), managed))
        return resolved;
    for (const ModelProfiles::Profile &profile : profiles) {
        if (ModelProfiles::translateRole(profile))
            return &profile;
    }
    return nullptr;
}

void AppController::recomputeCapabilities()
{
    if (m_recomputing)
        return;
    m_recomputing = true;

    const ModelProfiles::Profile *profile = resolveActiveProfile();
    const ModelProfiles::TranslateRole *role = profile ? ModelProfiles::translateRole(*profile) : nullptr;
    const QString uiLang = m_ui.language();

    const QString prevSource = m_sourceLang;
    const QString prevTarget = m_targetLang;
    const QString prevStyle = m_styleId;
    const bool prevCanSwap = m_canSwapLanguages;
    const bool prevGlossarySupported = m_glossarySupported;
    const bool prevVisionSupported = m_visionSupported;
    const bool prevStylesSupported = m_stylesSupported;
    const QVariantList prevStyles = m_styles;

    if (!profile || !role) {
        m_activeModelId.clear();
        m_activeModelTitle.clear();
        m_sourceLanguages.clear();
        m_targetLanguages.clear();
        m_styles.clear();
        m_stylesSupported = false;
        m_glossarySupported = false;
        m_visionSupported = false;
        m_canSwapLanguages = false;
        m_cachedCapsModelId.clear();
        m_cachedCapsUiLang.clear();
        m_cachedCapsTargetSourceLang.clear();
        m_cachedCapsStyleTargetLang.clear();
        m_recomputing = false;
        syncImageUnsupportedState();
        syncSourceTranslatableState();
        emit modelCapabilitiesChanged();
        if (prevCanSwap != m_canSwapLanguages)
            emit canSwapLanguagesChanged();
        if (prevGlossarySupported != m_glossarySupported)
            emit glossaryIdChanged();
        return;
    }

    const bool rebuildLists = (m_cachedCapsModelId != profile->id || m_cachedCapsUiLang != uiLang);
    bool capabilitiesChanged = rebuildLists || m_activeModelId != profile->id || m_activeModelTitle != profile->title || prevVisionSupported != role->visionSupported;

    m_activeModelId = profile->id;
    m_activeModelTitle = profile->title;
    m_visionSupported = role->visionSupported;

    QStringList sourceCodes = ModelProfiles::sourceLanguagesFor(*role);
    if (role->autoDetectSource && !sourceCodes.contains(QStringLiteral("auto")))
        sourceCodes.prepend(QStringLiteral("auto"));

    const QString nextSource = pickSourceLang(m_settings.sourceLang(), sourceCodes, role->autoDetectSource);
    m_sourceLang = nextSource;
    if (m_settings.sourceLang() != nextSource)
        m_settings.setSourceLang(nextSource);

    const QStringList targetCodes = ModelProfiles::targetLanguagesFor(*role, nextSource);
    const bool isPairsMode = (role->languageMode == QLatin1String("pairs"));

    if (rebuildLists) {
        if (!isPairsMode) {
            QVariantList sortedTargets = buildSortedLanguageList(targetCodes, uiLang);
            m_targetLanguages = sortedTargets;
            if (role->autoDetectSource) {
                QVariantList sortedSources;
                sortedSources.reserve(sortedTargets.size() + 1);
                sortedSources.append(makeAutoLanguageItem(uiLang));
                sortedSources.append(sortedTargets);
                m_sourceLanguages = std::move(sortedSources);
            } else {
                m_sourceLanguages = sortedTargets;
            }
        } else {
            m_sourceLanguages = buildSortedLanguageList(sourceCodes, uiLang);
            m_targetLanguages = buildSortedLanguageList(targetCodes, uiLang);
        }
        m_cachedCapsModelId = profile->id;
        m_cachedCapsUiLang = uiLang;
        m_cachedCapsTargetSourceLang = nextSource;
    } else if (isPairsMode && m_cachedCapsTargetSourceLang != nextSource) {
        m_targetLanguages = buildSortedLanguageList(targetCodes, uiLang);
        m_cachedCapsTargetSourceLang = nextSource;
        capabilitiesChanged = true;
    }

    const QString nextTarget = pickTargetLang(m_settings.targetLang(), nextSource, targetCodes);
    m_targetLang = nextTarget;
    if (m_settings.targetLang() != nextTarget)
        m_settings.setTargetLang(nextTarget);

    m_canSwapLanguages = ModelProfiles::canSwap(*role, nextSource, nextTarget);

    bool hasTargetScopedStyles = false;
    for (const ModelProfiles::StylePreset &preset : role->styles) {
        if (!preset.targetLangs.isEmpty()) {
            hasTargetScopedStyles = true;
            break;
        }
    }

    QList<ModelProfiles::StylePreset> applicableStyles;
    applicableStyles.reserve(role->styles.size());
    bool hasNonEmptyStylePrompt = false;
    for (const ModelProfiles::StylePreset &preset : role->styles) {
        if (!ModelProfiles::styleAppliesToTarget(preset, nextTarget))
            continue;
        applicableStyles.append(preset);
        if (!preset.prompt.isEmpty())
            hasNonEmptyStylePrompt = true;
    }

    m_stylesSupported = role->stylesSupported && !applicableStyles.isEmpty() && (!hasTargetScopedStyles || hasNonEmptyStylePrompt);
    QStringList styleIds;
    if (m_stylesSupported) {
        styleIds.reserve(applicableStyles.size());
        for (const ModelProfiles::StylePreset &preset : applicableStyles)
            styleIds.append(preset.id);
    }
    if (rebuildLists || (hasTargetScopedStyles && m_cachedCapsStyleTargetLang != nextTarget)) {
        QVariantList styleList;
        if (m_stylesSupported) {
            styleList.reserve(applicableStyles.size());
            for (const ModelProfiles::StylePreset &preset : applicableStyles)
                styleList.append(QVariantMap{{QStringLiteral("id"), preset.id}, {QStringLiteral("label"), styleLabel(preset, uiLang)}});
        }
        m_styles = std::move(styleList);
        m_cachedCapsStyleTargetLang = nextTarget;
        if (!rebuildLists && (m_styles != prevStyles || m_stylesSupported != prevStylesSupported))
            capabilitiesChanged = true;
    }

    QString nextStyle = QStringLiteral("default");
    if (m_stylesSupported) {
        const QString savedStyle = m_settings.styleId();
        if (styleIds.contains(savedStyle))
            nextStyle = savedStyle;
        else if (!styleIds.contains(nextStyle))
            nextStyle = styleIds.first();
    }
    m_styleId = nextStyle;
    if (m_settings.styleId() != nextStyle)
        m_settings.setStyleId(nextStyle);

    m_glossarySupported = role->glossarySupported;
    m_glossaryId = m_settings.glossaryId();

    m_recomputing = false;

    syncImageUnsupportedState();
    syncSourceTranslatableState();

    if (capabilitiesChanged)
        emit modelCapabilitiesChanged();
    if (prevSource != m_sourceLang)
        emit sourceLangChanged();
    if (prevTarget != m_targetLang)
        emit targetLangChanged();
    if (prevCanSwap != m_canSwapLanguages)
        emit canSwapLanguagesChanged();
    if (prevStyle != m_styleId)
        emit styleIdChanged();
    if (prevGlossarySupported != m_glossarySupported)
        emit glossaryIdChanged();
}

void AppController::recomputeInstalledModels()
{
    QVariantList nextModels;
    int nextActiveIndex = -1;

    const QString task = QString::fromLatin1(SettingsStore::kTaskTranslate);
    if (m_settings.isManagedRole(task)) {
        auto *model = qobject_cast<gladllm::ModelQuantModel *>(m_runtime.modelInstaller().quantModel(task));
        if (model) {
            const int rows = model->rowCount();
            for (int row = 0; row < rows; ++row) {
                const QModelIndex idx = model->index(row, 0);
                const QString key = model->data(idx, gladllm::ModelQuantModel::KeyRole).toString();
                const QString title = model->data(idx, gladllm::ModelQuantModel::TitleRole).toString();
                const QVariantList quants = model->data(idx, gladllm::ModelQuantModel::QuantsRole).toList();

                QList<QVariantMap> installed;
                for (const QVariant &quantVar : quants) {
                    const QVariantMap q = quantVar.toMap();
                    if (q.value(QStringLiteral("installed")).toBool())
                        installed.append(q);
                }

                const bool showQuant = installed.size() > 1;
                for (const QVariantMap &q : std::as_const(installed)) {
                    const QString quantId = q.value(QStringLiteral("id")).toString();
                    const bool active = q.value(QStringLiteral("active")).toBool();
                    const QString label = showQuant ? QStringLiteral("%1 · %2").arg(title, quantId) : title;
                    nextModels.append(QVariantMap{
                        {QStringLiteral("key"), key},
                        {QStringLiteral("quantId"), quantId},
                        {QStringLiteral("label"), label},
                        {QStringLiteral("active"), active},
                    });
                    if (active)
                        nextActiveIndex = static_cast<int>(nextModels.size()) - 1;
                }
            }
        }
    }

    if (m_installedModels == nextModels && m_activeInstalledModelIndex == nextActiveIndex)
        return;

    m_installedModels = std::move(nextModels);
    m_activeInstalledModelIndex = nextActiveIndex;
    emit installedModelsChanged();
}

void AppController::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message)
        return;
    m_errorMessage = message;
    emit errorMessageChanged();
}

void AppController::setStatusMessage(const QString &message)
{
    if (m_statusMessage == message)
        return;
    m_statusMessage = message;
    emit statusMessageChanged();
}

void AppController::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void AppController::updateElapsed()
{
    if (!m_elapsedTimer.isValid())
        return;
    const qint64 ms = m_elapsedTimer.elapsed();
    if (m_elapsedMs != ms) {
        m_elapsedMs = ms;
        emit elapsedMsChanged();
    }
}

void AppController::syncTargetEmptyState()
{
    const bool hasText = !m_targetText.isEmpty();
    if (m_hasTargetText == hasText)
        return;
    m_hasTargetText = hasText;
    emit hasTargetTextChanged();
}

void AppController::syncSourceTranslatableState()
{
    const bool hasText = m_hasSourceImage ? m_visionSupported : !m_sourceText.trimmed().isEmpty();
    if (m_hasTranslatableSource == hasText)
        return;
    m_hasTranslatableSource = hasText;
    emit hasTranslatableSourceChanged();
}

void AppController::syncImageUnsupportedState()
{
    const bool unsupported = m_hasSourceImage && !m_visionSupported;
    if (m_imageUnsupportedByActiveModel == unsupported)
        return;
    m_imageUnsupportedByActiveModel = unsupported;
    emit imageUnsupportedChanged();
}

void AppController::setSourceImage(const QImage &image, const QString &label, bool fromClipboard)
{
    if (!m_sourceFileName.isEmpty()) {
        m_sourceFileName.clear();
        emit sourceFileNameChanged();
    }
    if (!m_sourceText.isEmpty()) {
        m_sourceText.clear();
        emit sourceTextChanged();
    }
    m_sourceImage = image;
    m_hasSourceImage = !image.isNull();
    m_sourceImageLabel = label;
    m_sourceImageFromClipboard = fromClipboard;
    ++m_sourceImageRevision;
    emit sourceImageUpdated(m_sourceImage);
    emit sourceImageChanged();
    syncImageUnsupportedState();
    syncSourceTranslatableState();
}

void AppController::clearSourceImage()
{
    if (!m_hasSourceImage && m_sourceImageLabel.isEmpty())
        return;
    m_sourceImage = QImage();
    m_hasSourceImage = false;
    m_sourceImageLabel.clear();
    m_sourceImageFromClipboard = false;
    ++m_sourceImageRevision;
    emit sourceImageUpdated(QImage());
    emit sourceImageChanged();
    syncImageUnsupportedState();
    syncSourceTranslatableState();
}

QString AppController::localPathFromUrl(const QUrl &url)
{
    if (url.isEmpty())
        return {};
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

}  // namespace gladtranslate
