#include "config/RequestProfileStore.h"

#include "config/SettingsStore.h"
#include "gladllm/RuntimePaths.h"

#include <QDir>

namespace gladtranslate {

namespace {

constexpr int kSchemaVersion = 1;
constexpr const char *kUserFileName = "requestTranslate.json";

}  // namespace

RequestProfileStore::RequestProfileStore(SettingsStore &settings, QObject *parent)
    : QObject(parent), m_settings(settings), m_profiles(QString(), kSchemaVersion, QStringLiteral("RequestProfileStore"), QString()), m_model(new RequestParametersModel(this)),
      m_profileModels(new RequestProfileListModel(this))
{
    const QString dir = gladllm::RuntimePaths(m_settings.runtimeRootDir(), m_settings.runtimeModelsDir()).profilesDir();
    m_profiles.setUserPath(QDir(dir).filePath(QString::fromLatin1(kUserFileName)));
    setModelProfiles(ModelProfiles::instance());

    connect(&m_settings, &SettingsStore::requestProfileIdChanged, this, [this] { followActiveProfile(); });
    connect(&m_settings, &SettingsStore::connectionModeChanged, this, [this] { followActiveProfile(); });
    connect(&m_settings, &SettingsStore::taskRuntimeModesChanged, this, [this] { followActiveProfile(); });
}

void RequestProfileStore::setModelProfiles(const QList<ModelProfiles::Profile> &profiles)
{
    m_modelProfiles = profiles;

    QList<ModelProfiles::Profile> translateProfiles;
    QList<RequestProfile> builtIn;
    for (const ModelProfiles::Profile &profile : profiles) {
        const ModelProfiles::TranslateRole *role = ModelProfiles::translateRole(profile);
        if (!role)
            continue;
        translateProfiles.append(profile);
        RequestProfile request;
        request.id = profile.id;
        request.parameters = role->request;
        request.sortByOrder();
        builtIn.append(request);
    }

    m_profileModels->resetFrom(translateProfiles);
    m_profiles.setBuiltIn(builtIn);
    m_profiles.reloadUserProfiles();
    reloadDraft();
}

QString RequestProfileStore::externalProfileId() const
{
    return ModelProfiles::defaultExternalIdForRole(m_modelProfiles);
}

bool RequestProfileStore::hasUserProfile() const
{
    return m_profiles.hasUserProfile();
}

QString RequestProfileStore::activeProfileId() const
{
    const bool managed = m_settings.isManagedRole(QString::fromLatin1(SettingsStore::kTaskTranslate));
    if (const ModelProfiles::Profile *resolved = ModelProfiles::resolveForMode(m_modelProfiles, m_settings.requestProfileId(), managed))
        return resolved->id;
    if (!m_profiles.builtIn().isEmpty())
        return m_profiles.builtIn().constFirst().id;
    return m_settings.requestProfileId();
}

RequestProfile RequestProfileStore::activeProfile() const
{
    return m_profiles.merged(activeProfileId());
}

void RequestProfileStore::loadDraftForId(const QString &profileId)
{
    m_draftProfileId = profileId;
    if (m_pendingDrafts.contains(profileId))
        m_model->resetFrom(m_pendingDrafts.value(profileId));
    else
        m_model->resetFrom(m_profiles.merged(profileId).parameters);
    emit draftProfileChanged();
}

void RequestProfileStore::selectDraftProfile(const QString &profileId)
{
    loadDraftForId(profileId.isEmpty() ? activeProfileId() : profileId);
}

void RequestProfileStore::reloadDraft()
{
    m_pendingDrafts.clear();
    loadDraftForId(activeProfileId());
}

void RequestProfileStore::followActiveProfile()
{
    if (activeProfileId() != m_draftProfileId)
        loadDraftForId(activeProfileId());
}

bool RequestProfileStore::setDraftValue(int row, const QString &text)
{
    const bool ok = m_model->setValue(row, text);
    if (ok && !m_draftProfileId.isEmpty())
        m_pendingDrafts.insert(m_draftProfileId, m_model->parameters());
    return ok;
}

void RequestProfileStore::saveDraft()
{
    if (m_pendingDrafts.isEmpty()) {
        if (m_draftProfileId.isEmpty())
            return;

        RequestProfile draft;
        draft.id = m_draftProfileId;
        draft.parameters = m_model->parameters();
        draft.sortByOrder();

        if (!m_profiles.putUserProfile(draft))
            return;
        emit profileChanged();
        return;
    }

    bool changed = false;
    for (auto it = m_pendingDrafts.constBegin(); it != m_pendingDrafts.constEnd(); ++it) {
        if (it.key().isEmpty())
            continue;
        RequestProfile draft;
        draft.id = it.key();
        draft.parameters = it.value();
        draft.sortByOrder();
        if (m_profiles.putUserProfile(draft))
            changed = true;
    }
    m_pendingDrafts.clear();
    if (changed)
        emit profileChanged();
}

void RequestProfileStore::loadDefaultDraft()
{
    if (const RequestProfile *builtIn = m_profiles.findBuiltIn(m_draftProfileId))
        m_model->resetFrom(builtIn->parameters);
    else
        m_model->resetFrom(QList<RequestParameter>());
    if (!m_draftProfileId.isEmpty())
        m_pendingDrafts.insert(m_draftProfileId, m_model->parameters());
}

void RequestProfileStore::resetToDefaults()
{
    m_pendingDrafts.clear();
    m_profiles.resetToBuiltIn();
    reloadDraft();
    emit profileChanged();
}

}  // namespace gladtranslate
