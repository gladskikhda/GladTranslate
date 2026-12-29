#pragma once

#include <utility>

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

#include "core/RequestProfile.h"
#include "gladllm/LaunchProfile.h"

namespace gladtranslate {

class ModelProfiles
{
public:
    struct StylePreset {
        QString id;
        QString titleEn;
        QString titleRu;
        QString prompt;
        QStringList targetLangs;
    };

    struct TranslateRole {
        QString alias;
        bool isDefault = false;
        int defaultRank = 0;
        QString wireProtocol = QStringLiteral("chat");
        QString endpoint;
        bool trimsLeadingWhitespace = false;
        int maxOutput = 0;
        int maxContextTokens = 0;
        bool visionSupported = false;
        bool autoDetectSource = false;
        QString languageMode = QStringLiteral("list");
        QStringList languageCodes;
        QList<std::pair<QString, QString>> languagePairs;
        QHash<QString, QString> targetHeaders;
        bool stylesSupported = false;
        QList<StylePreset> styles;
        bool glossarySupported = false;
        QString glossaryHeader;
        QString glossaryEntryTemplate;
        QString glossarySeparator;
        QString glossaryFooter;
        QString systemPrompt;
        QString userPrompt;
        QString userPromptWithSource;
        QString imageUserPrompt;
        QString imageUserPromptWithSource;
        QString completionPrompt;
        QString completionPromptWithSource;
        QList<gladllm::LaunchParameter> launch;
        QList<RequestParameter> request;
    };

    struct Quant {
        QString id;
        QString file;
        QString sha256;
        qint64 sizeBytes = 0;
    };

    struct Module {
        QString id;
        QString file;
        QString sha256;
        QString repo;
        QString revision;
        qint64 sizeBytes = 0;
    };

    struct Memory {
        int nLayer = 0;
        int nKvLayers = 0;
        int nHead = 0;
        int nKvHead = 0;
        int headDim = 0;
        int nEmbd = 0;
        int nFf = 0;
        int nMoeLayers = 0;
        int nExpertUsed = 0;
        int nExpertFf = 0;
        int visionTokens = 0;
        qint64 visionBytesPerToken = 0;
        qint64 visionBufferBytes = 0;
        qint64 draftBytes = 0;
        qint64 draftKvBytesPerToken = 0;
        qint64 draftContextBytes = 0;
        qint64 workingSetBytesPerToken = 0;
        qint64 workingSetContextBytes = 0;
        qint64 kvBytesPerToken = 0;
        qint64 kvBytesFixed = 0;
        bool cpuOffload = false;
        qint64 ramHeadroomBytes = 0;
        bool valid = false;
    };

    struct Files {
        QString repo;
        QString revision;
        QList<Quant> quants;
        Module mmproj;
        Module mtp;
    };

    struct Provenance {
        QString sourceRepo;
        QString sourceRevision;
        QString sourceLicense;
        QString sourceWeightsSha256;
        QString converterTool;
        QString converterRef;
        QString converterScript;
        QString publishedRepo;
        QString publishedRevision;

        bool isEmpty() const { return sourceRepo.isEmpty() && converterTool.isEmpty(); }
    };

    struct Profile {
        QString id;
        QString title;
        QString minBuild;
        QString license;
        QString runtimeNote;
        bool isDefault = false;
        bool externalOnly = false;
        Files files;
        Memory memory;
        Provenance provenance;
        QHash<QString, TranslateRole> roles;
    };

    static constexpr const char *kResourceDir = ":/profiles/models";
    static constexpr const char *kTranslateRole = "translate";

    static QList<Profile> loadFrom(const QString &directory, QString &error);
    static QList<Profile> loadMerged(const QString &builtInDir, const QString &userDir, QStringList &warnings);
    static QList<Profile> loadBuiltIn(QString &error);
    static QList<Profile> loadInstance(const QString &userDir, QStringList *warnings = nullptr);
    static void resetInstance();
    static const QList<Profile> &instance();

    static const Profile *find(const QList<Profile> &profiles, const QString &id);
    static const Profile *findBuiltIn(const QString &id);
    static const Profile *resolveForMode(const QList<Profile> &profiles, const QString &requestedId, bool managed);
    static const TranslateRole *translateRole(const Profile &profile);
    static const TranslateRole *translateRole(const QString &modelId);

    static QString idForRepo(const QList<Profile> &profiles, const QString &repo);
    static QString defaultIdForRole(const QList<Profile> &profiles);
    static QString defaultExternalIdForRole(const QList<Profile> &profiles);
    static QString provenanceLine(const Profile &profile);

    static QStringList sourceLanguagesFor(const TranslateRole &role);
    static QStringList targetLanguagesFor(const TranslateRole &role, const QString &sourceCode);
    static bool canSwap(const TranslateRole &role, const QString &sourceCode, const QString &targetCode);
    static bool styleAppliesToTarget(const StylePreset &preset, const QString &targetLang);
};

}  // namespace gladtranslate
