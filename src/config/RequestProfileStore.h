#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

#include "config/RequestParametersModel.h"
#include "config/RequestProfileListModel.h"
#include "core/ModelProfiles.h"
#include "gladllm/ProfileStore.h"

namespace gladtranslate {

class SettingsStore;

class RequestProfileStore : public QObject
{
    Q_OBJECT
    Q_PROPERTY(gladtranslate::RequestParametersModel *draftModel READ draftModel CONSTANT)
    Q_PROPERTY(gladtranslate::RequestProfileListModel *profileModel READ profileModel CONSTANT)
    Q_PROPERTY(QString draftProfileId READ draftProfileId NOTIFY draftProfileChanged)

public:
    explicit RequestProfileStore(SettingsStore &settings, QObject *parent = nullptr);
    void setModelProfiles(const QList<ModelProfiles::Profile> &profiles);

    RequestParametersModel *draftModel() const { return m_model; }
    RequestProfileListModel *profileModel() const { return m_profileModels; }
    QString draftProfileId() const { return m_draftProfileId; }

    QString activeProfileId() const;
    RequestProfile activeProfile() const;

    Q_INVOKABLE QString externalProfileId() const;
    Q_INVOKABLE bool hasUserProfile() const;
    Q_INVOKABLE void selectDraftProfile(const QString &profileId);
    Q_INVOKABLE void reloadDraft();
    Q_INVOKABLE bool setDraftValue(int row, const QString &text);
    Q_INVOKABLE void saveDraft();
    Q_INVOKABLE void loadDefaultDraft();
    Q_INVOKABLE void resetToDefaults();

signals:
    void profileChanged();
    void draftProfileChanged();

private:
    SettingsStore &m_settings;
    gladllm::ProfileStore<RequestProfile> m_profiles;
    QList<ModelProfiles::Profile> m_modelProfiles;
    QHash<QString, QList<RequestParameter>> m_pendingDrafts;
    QString m_draftProfileId;
    RequestParametersModel *m_model = nullptr;
    RequestProfileListModel *m_profileModels = nullptr;

    void loadDraftForId(const QString &profileId);
    void followActiveProfile();
};

}  // namespace gladtranslate
