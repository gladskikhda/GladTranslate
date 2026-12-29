#include <QtTest>

#include <QEventLoop>
#include <QFutureWatcher>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include "core/ModelProfiles.h"
#include "core/TranslationRequest.h"
#include "core/TranslationResult.h"
#include "gladllm/ConnectionConfig.h"
#include "models/ChatTranslationModel.h"
#include "models/CompletionTranslationModel.h"
#include "models/TranslationModel.h"

using gladllm::ConnectionConfig;
using gladtranslate::GlossaryEntry;
using gladtranslate::ModelProfiles;
using gladtranslate::RequestParameter;
using gladtranslate::RequestValueKind;
using gladtranslate::TranslationModel;
using gladtranslate::TranslationRequest;
using gladtranslate::TranslationResult;

namespace {

ModelProfiles::Profile makeHyMt3Profile()
{
    ModelProfiles::Profile profile;
    profile.id = QStringLiteral("hy-mt3");
    profile.title = QStringLiteral("HY-MT3");

    ModelProfiles::TranslateRole role;
    role.alias = QStringLiteral("hy-mt3");
    role.wireProtocol = QStringLiteral("chat");
    role.endpoint = QStringLiteral("/v1/chat/completions");
    role.autoDetectSource = true;
    role.languageMode = QStringLiteral("list");
    role.languageCodes = {QStringLiteral("en"), QStringLiteral("ru"), QStringLiteral("zh")};

    role.glossarySupported = true;
    role.glossaryHeader = QStringLiteral("Refer to the following translation:\n");
    role.glossaryEntryTemplate = QStringLiteral("{source} translated into {target}");
    role.glossarySeparator = QStringLiteral("\n");
    role.glossaryFooter = QStringLiteral("\n\n");

    role.stylesSupported = true;
    role.styles.append({QStringLiteral("default"), QStringLiteral("Default"), QStringLiteral("По умолчанию"), QString(), {}});
    role.styles.append({QStringLiteral("formal"), QStringLiteral("Formal"), QStringLiteral("Официальный"), QStringLiteral("Use a formal register.\n"), {}});

    role.systemPrompt = QString();
    role.userPrompt = QStringLiteral("{glossary_block}{style_block}Translate the following text into {target_lang}, and output only the translated text.\n\n{source_text}");
    role.userPromptWithSource =
        QStringLiteral("{glossary_block}{style_block}Translate the following text from {source_lang} into {target_lang}, and output only the translated text.\n\n{source_text}");

    RequestParameter temp;
    temp.name = QStringLiteral("temperature");
    temp.order = 1;
    temp.kind = RequestValueKind::Number;
    temp.value = 0.7;
    role.request.append(temp);

    RequestParameter topP;
    topP.name = QStringLiteral("top_p");
    topP.order = 2;
    topP.kind = RequestValueKind::Number;
    topP.value = 0.6;
    role.request.append(topP);

    profile.roles.insert(QLatin1String(ModelProfiles::kTranslateRole), role);
    return profile;
}

ModelProfiles::Profile makeYandexWmt26Profile()
{
    ModelProfiles::Profile profile;
    profile.id = QStringLiteral("yandex-8b-wmt26");
    profile.title = QStringLiteral("Yandex 8B WMT26");

    ModelProfiles::TranslateRole role;
    role.alias = QStringLiteral("yandex-8b-wmt26");
    role.wireProtocol = QStringLiteral("completion");
    role.endpoint = QStringLiteral("/v1/completions");
    role.trimsLeadingWhitespace = true;
    role.languageMode = QStringLiteral("pairs");
    role.languagePairs = {{QStringLiteral("en"), QStringLiteral("ru")}, {QStringLiteral("ru"), QStringLiteral("en")}};
    role.targetHeaders.insert(QStringLiteral("ru"), QStringLiteral("Текст для перевода на русский:"));
    role.targetHeaders.insert(QStringLiteral("en"), QStringLiteral("Text to translate into English:"));

    role.stylesSupported = true;
    role.styles.append({QStringLiteral("software"), QStringLiteral("Software"), QStringLiteral("ПО"), QStringLiteral("Translate as software UI text."), {}});

    role.completionPrompt = QStringLiteral("{style_block}\n{target_header}\n{source_text}");

    RequestParameter temp;
    temp.name = QStringLiteral("temperature");
    temp.order = 1;
    temp.kind = RequestValueKind::Number;
    temp.value = 0.0;
    role.request.append(temp);

    profile.roles.insert(QLatin1String(ModelProfiles::kTranslateRole), role);
    return profile;
}

class LocalSseServer : public QObject
{
    Q_OBJECT

public:
    explicit LocalSseServer(QObject *parent = nullptr) : QObject(parent)
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this]() {
            QTcpSocket *socket = m_server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                m_buffer += socket->readAll();
                const qsizetype headerEnd = m_buffer.indexOf("\r\n\r\n");
                if (headerEnd < 0)
                    return;
                const QByteArray head = m_buffer.left(headerEnd);
                const qsizetype firstLineEnd = head.indexOf("\r\n");
                const QByteArray requestLine = firstLineEnd >= 0 ? head.left(firstLineEnd) : head;
                const QList<QByteArray> parts = requestLine.split(' ');
                if (parts.size() >= 2)
                    m_lastPath = QString::fromUtf8(parts[1]);

                qsizetype contentLength = 0;
                for (const QByteArray &line : head.split('\n')) {
                    if (line.trimmed().toLower().startsWith("content-length:"))
                        contentLength = line.mid(line.indexOf(':') + 1).trimmed().toLongLong();
                }
                if (m_buffer.size() < headerEnd + 4 + contentLength)
                    return;
                m_lastBody = m_buffer.mid(headerEnd + 4, contentLength);
                m_buffer.clear();

                if (m_handler)
                    m_handler(socket);
            });
        });
    }

    bool listen() { return m_server.listen(QHostAddress::LocalHost, 0); }
    QString baseUrl() const { return QStringLiteral("http://127.0.0.1:%1").arg(m_server.serverPort()); }
    QString lastPath() const { return m_lastPath; }
    QByteArray lastBody() const { return m_lastBody; }
    void setHandler(std::function<void(QTcpSocket *)> handler) { m_handler = std::move(handler); }

private:
    QTcpServer m_server;
    QByteArray m_buffer;
    QString m_lastPath;
    QByteArray m_lastBody;
    std::function<void(QTcpSocket *)> m_handler;
};

}  // namespace

class TestTranslationModels : public QObject
{
    Q_OBJECT

private slots:
    void chatModelRendersHyMt3PromptWithGlossaryAndStyle()
    {
        auto model = TranslationModel::create(makeHyMt3Profile());
        QVERIFY(model != nullptr);
        QCOMPARE(model->endpointPath(), QStringLiteral("/v1/chat/completions"));

        TranslationRequest req;
        req.sourceText = QStringLiteral("Open the dashboard.");
        req.targetLang = QStringLiteral("ru");
        req.styleId = QStringLiteral("formal");
        req.matchedGlossary = {GlossaryEntry{QStringLiteral("dashboard"), QStringLiteral("панель управления"), QString()}};
        RequestParameter overrideTemp;
        overrideTemp.name = QStringLiteral("temperature");
        overrideTemp.kind = RequestValueKind::Number;
        overrideTemp.value = 0.2;
        req.parameters = {overrideTemp};

        const QByteArray payload = model->buildRequestBody(req, true);
        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
        QCOMPARE(err.error, QJsonParseError::NoError);
        QVERIFY(doc.isObject());

        const QJsonObject obj = doc.object();
        QCOMPARE(obj.value(QStringLiteral("stream")).toBool(), true);
        QCOMPARE(obj.value(QStringLiteral("temperature")).toDouble(), 0.2);
        QCOMPARE(obj.value(QStringLiteral("top_p")).toDouble(), 0.6);

        const QJsonArray messages = obj.value(QStringLiteral("messages")).toArray();
        QCOMPARE(messages.size(), 1);
        QCOMPARE(messages[0].toObject().value(QStringLiteral("role")).toString(), QStringLiteral("user"));

        const QString content = messages[0].toObject().value(QStringLiteral("content")).toString();
        QVERIFY(content.contains(QStringLiteral("Refer to the following translation:\ndashboard translated into панель управления")));
        QVERIFY(content.contains(QStringLiteral("Use a formal register.")));
        QVERIFY(content.contains(QStringLiteral("Translate the following text into Russian")));
        QVERIFY(content.endsWith(QStringLiteral("Open the dashboard.")));
    }

    void chatModelStreamsDeltasAndStripsThinkTags()
    {
        LocalSseServer server;
        QVERIFY(server.listen());

        server.setHandler([](QTcpSocket *socket) {
            socket->write("HTTP/1.1 200 OK\r\n"
                          "Content-Type: text/event-stream\r\n"
                          "Cache-Control: no-cache\r\n"
                          "Connection: close\r\n\r\n");
            const QStringList chunks = {
                QStringLiteral("<th"),
                QStringLiteral("ink>pl"),
                QStringLiteral("an</th"),
                QStringLiteral("ink>Привет, "),
                QStringLiteral("мир!"),
            };
            for (const QString &piece : chunks) {
                QJsonObject delta;
                delta.insert(QStringLiteral("content"), piece);
                QJsonObject choice;
                choice.insert(QStringLiteral("delta"), delta);
                QJsonObject root;
                root.insert(QStringLiteral("choices"), QJsonArray{choice});
                socket->write("data: " + QJsonDocument(root).toJson(QJsonDocument::Compact) + "\n\n");
            }
            socket->write("data: [DONE]\n\n");
            socket->flush();
            socket->disconnectFromHost();
        });

        auto model = TranslationModel::create(makeHyMt3Profile());
        QVERIFY(model != nullptr);

        ConnectionConfig conn;
        conn.baseUrl = server.baseUrl();
        conn.modelId = QStringLiteral("hy-mt3");
        conn.connectionTimeoutMs = 2000;
        conn.responseTimeoutMs = 5000;

        TranslationRequest req;
        req.sourceText = QStringLiteral("Hello, world!");
        req.targetLang = QStringLiteral("ru");

        QString streamed;
        QFuture<TranslationResult> future = model->translateStream(req, conn, [&streamed](const QString &delta) { streamed += delta; });

        QEventLoop loop;
        QFutureWatcher<TranslationResult> watcher;
        connect(&watcher, &QFutureWatcher<TranslationResult>::finished, &loop, &QEventLoop::quit);
        watcher.setFuture(future);
        loop.exec();

        const TranslationResult result = future.result();
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.cancelled, false);
        QCOMPARE(server.lastPath(), QStringLiteral("/v1/chat/completions"));
        QCOMPARE(streamed, QStringLiteral("Привет, мир!"));
        QCOMPARE(result.text, QStringLiteral("Привет, мир!"));
        QVERIFY(!result.text.contains(QStringLiteral("<think>")));
        QVERIFY(!result.text.contains(QStringLiteral("</think>")));
    }

    void chatModelHandlesUnclosedThinkAndFalseTagPrefix()
    {
        LocalSseServer server;
        QVERIFY(server.listen());

        server.setHandler([](QTcpSocket *socket) {
            socket->write("HTTP/1.1 200 OK\r\n"
                          "Content-Type: text/event-stream\r\n"
                          "Connection: close\r\n\r\n");
            const QStringList chunks = {
                QStringLiteral("a <thi"),
                QStringLiteral("s <think>hidden"),
                QStringLiteral(" reasoning"),
            };
            for (const QString &piece : chunks) {
                QJsonObject delta;
                delta.insert(QStringLiteral("content"), piece);
                QJsonObject choice;
                choice.insert(QStringLiteral("delta"), delta);
                QJsonObject root;
                root.insert(QStringLiteral("choices"), QJsonArray{choice});
                socket->write("data: " + QJsonDocument(root).toJson(QJsonDocument::Compact) + "\n\n");
            }
            socket->write("data: [DONE]\n\n");
            socket->flush();
            socket->disconnectFromHost();
        });

        auto model = TranslationModel::create(makeHyMt3Profile());
        ConnectionConfig conn;
        conn.baseUrl = server.baseUrl();
        conn.modelId = QStringLiteral("hy-mt3");

        TranslationRequest req;
        req.sourceText = QStringLiteral("test");
        req.targetLang = QStringLiteral("ru");

        QString streamed;
        QFuture<TranslationResult> future = model->translateStream(req, conn, [&streamed](const QString &delta) { streamed += delta; });

        QEventLoop loop;
        QFutureWatcher<TranslationResult> watcher;
        connect(&watcher, &QFutureWatcher<TranslationResult>::finished, &loop, &QEventLoop::quit);
        watcher.setFuture(future);
        loop.exec();

        const TranslationResult result = future.result();
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(streamed, QStringLiteral("a <this "));
        QCOMPARE(result.text, QStringLiteral("a <this "));
    }

    void completionModelRendersYandexWmt26PromptAndStreams()
    {
        LocalSseServer server;
        QVERIFY(server.listen());

        server.setHandler([](QTcpSocket *socket) {
            socket->write("HTTP/1.1 200 OK\r\n"
                          "Content-Type: text/event-stream\r\n"
                          "Connection: close\r\n\r\n");
            for (const QString &piece : {QStringLiteral(" "), QStringLiteral("Сохранить "), QStringLiteral("файл")}) {
                QJsonObject choice;
                choice.insert(QStringLiteral("text"), piece);
                QJsonObject root;
                root.insert(QStringLiteral("choices"), QJsonArray{choice});
                socket->write("data: " + QJsonDocument(root).toJson(QJsonDocument::Compact) + "\n\n");
            }
            socket->write("data: [DONE]\n\n");
            socket->flush();
            socket->disconnectFromHost();
        });

        auto model = TranslationModel::create(makeYandexWmt26Profile());
        QVERIFY(model != nullptr);
        QCOMPARE(model->endpointPath(), QStringLiteral("/v1/completions"));

        TranslationRequest req;
        req.sourceText = QStringLiteral("Save file");
        req.sourceLang = QStringLiteral("en");
        req.targetLang = QStringLiteral("ru");
        req.styleId = QStringLiteral("software");

        const QByteArray payload = model->buildRequestBody(req, true);
        const QJsonObject obj = QJsonDocument::fromJson(payload).object();
        QCOMPARE(obj.value(QStringLiteral("stream")).toBool(), true);
        QVERIFY(!obj.contains(QStringLiteral("messages")));
        QCOMPARE(obj.value(QStringLiteral("prompt")).toString(), QStringLiteral("Translate as software UI text.\nТекст для перевода на русский:\nSave file"));

        ConnectionConfig conn;
        conn.baseUrl = server.baseUrl();
        conn.modelId = QStringLiteral("yandex-8b-wmt26");

        QString streamed;
        QFuture<TranslationResult> future = model->translateStream(req, conn, [&streamed](const QString &delta) { streamed += delta; });

        QEventLoop loop;
        QFutureWatcher<TranslationResult> watcher;
        connect(&watcher, &QFutureWatcher<TranslationResult>::finished, &loop, &QEventLoop::quit);
        watcher.setFuture(future);
        loop.exec();

        const TranslationResult result = future.result();
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(server.lastPath(), QStringLiteral("/v1/completions"));
        QCOMPARE(streamed, QStringLiteral("Сохранить файл"));
        QCOMPARE(result.text, QStringLiteral("Сохранить файл"));
    }

    void abortCancelsActiveStreamCleanly()
    {
        LocalSseServer server;
        QVERIFY(server.listen());

        QTcpSocket *heldSocket = nullptr;
        server.setHandler([&heldSocket](QTcpSocket *socket) {
            heldSocket = socket;
            socket->write("HTTP/1.1 200 OK\r\n"
                          "Content-Type: text/event-stream\r\n"
                          "Connection: keep-alive\r\n\r\n");
            QJsonObject delta;
            delta.insert(QStringLiteral("content"), QStringLiteral("Начало"));
            QJsonObject choice;
            choice.insert(QStringLiteral("delta"), delta);
            QJsonObject root;
            root.insert(QStringLiteral("choices"), QJsonArray{choice});
            socket->write("data: " + QJsonDocument(root).toJson(QJsonDocument::Compact) + "\n\n");
            socket->flush();
        });

        auto model = TranslationModel::create(makeHyMt3Profile());
        ConnectionConfig conn;
        conn.baseUrl = server.baseUrl();
        conn.modelId = QStringLiteral("hy-mt3");
        conn.connectionTimeoutMs = 2000;
        conn.responseTimeoutMs = 10000;

        TranslationRequest req;
        req.sourceText = QStringLiteral("Long text");
        req.targetLang = QStringLiteral("ru");

        QString streamed;
        QFuture<TranslationResult> future = model->translateStream(req, conn, [&streamed, &model](const QString &delta) {
            streamed += delta;
            model->abort();
        });

        QEventLoop loop;
        QFutureWatcher<TranslationResult> watcher;
        connect(&watcher, &QFutureWatcher<TranslationResult>::finished, &loop, &QEventLoop::quit);
        watcher.setFuture(future);
        QTimer::singleShot(3000, &loop, &QEventLoop::quit);
        loop.exec();

        QVERIFY(future.isFinished());
        const TranslationResult result = future.result();
        QCOMPARE(result.ok, false);
        QCOMPARE(result.cancelled, true);
        QCOMPARE(streamed, QStringLiteral("Начало"));

        if (heldSocket)
            heldSocket->disconnectFromHost();
    }

    void glossaryFormattingDoesNotDoubleExpandTokens()
    {
        ModelProfiles::Profile profile = makeHyMt3Profile();
        profile.roles[QLatin1String(ModelProfiles::kTranslateRole)].glossaryEntryTemplate = QStringLiteral("{source} => {target} ({note})");
        auto model = TranslationModel::create(profile);
        QVERIFY(model != nullptr);

        TranslationRequest req;
        req.sourceText = QStringLiteral("Token {target}");
        req.targetLang = QStringLiteral("ru");
        req.matchedGlossary = {GlossaryEntry{QStringLiteral("{target}"), QStringLiteral("{note}"), QStringLiteral("literal")}};

        const QByteArray payload = model->buildRequestBody(req, false);
        const QJsonObject obj = QJsonDocument::fromJson(payload).object();
        const QString content = obj.value(QStringLiteral("messages")).toArray().at(0).toObject().value(QStringLiteral("content")).toString();
        QVERIFY2(content.contains(QStringLiteral("{target} => {note} (literal)")), qPrintable(content));
    }

    void builtInYandexProfileRendersSingleNewlineDomainPrompt()
    {
        QString error;
        const QList<ModelProfiles::Profile> builtIn = ModelProfiles::loadBuiltIn(error);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        const ModelProfiles::Profile *yandex = ModelProfiles::find(builtIn, QStringLiteral("yandex-8b-wmt26"));
        QVERIFY(yandex != nullptr);
        auto model = TranslationModel::create(*yandex);
        QVERIFY(model != nullptr);
        QVERIFY(model->trimsLeadingWhitespace());

        TranslationRequest req;
        req.sourceText = QStringLiteral("The committee announced the results on Tuesday.");
        req.sourceLang = QStringLiteral("en");
        req.targetLang = QStringLiteral("kk");
        req.styleId = QStringLiteral("news");

        const QJsonObject obj = QJsonDocument::fromJson(model->buildRequestBody(req, true)).object();
        const QString prompt = obj.value(QStringLiteral("prompt")).toString();
        QVERIFY(prompt.contains(QStringLiteral("В ответе возвращай только перевод.\nТекст для перевода на казахский:\n")));
        QVERIFY(!prompt.contains(QStringLiteral("\n\nТекст для перевода")));
        QCOMPARE(obj.value(QStringLiteral("temperature")).toDouble(), 0.0);
        QCOMPARE(obj.value(QStringLiteral("max_tokens")).toInt(), 2048);
        QCOMPARE(obj.value(QStringLiteral("repeat_penalty")).toDouble(), 1.0);
    }

    void requestParametersCannotOverwriteProtocolKeys()
    {
        auto chat = TranslationModel::create(makeHyMt3Profile());
        auto completion = TranslationModel::create(makeYandexWmt26Profile());
        QVERIFY(chat != nullptr && completion != nullptr);

        RequestParameter streamOverride;
        streamOverride.name = QStringLiteral("stream");
        streamOverride.kind = RequestValueKind::Boolean;
        streamOverride.value = false;

        RequestParameter modelOverride;
        modelOverride.name = QStringLiteral("model");
        modelOverride.kind = RequestValueKind::String;
        modelOverride.value = QStringLiteral("evil-model");

        RequestParameter messagesOverride;
        messagesOverride.name = QStringLiteral("messages");
        messagesOverride.kind = RequestValueKind::String;
        messagesOverride.value = QStringLiteral("hijacked");

        RequestParameter promptOverride;
        promptOverride.name = QStringLiteral("prompt");
        promptOverride.kind = RequestValueKind::String;
        promptOverride.value = QStringLiteral("hijacked");

        TranslationRequest req;
        req.sourceText = QStringLiteral("Hello");
        req.sourceLang = QStringLiteral("en");
        req.targetLang = QStringLiteral("ru");
        req.parameters = {streamOverride, modelOverride, messagesOverride, promptOverride};

        const QJsonObject chatObj = QJsonDocument::fromJson(chat->buildRequestBody(req, true)).object();
        QCOMPARE(chatObj.value(QStringLiteral("stream")).toBool(), true);
        QCOMPARE(chatObj.value(QStringLiteral("model")).toString(), QStringLiteral("hy-mt3"));
        QVERIFY(chatObj.value(QStringLiteral("messages")).isArray());

        const QJsonObject compObj = QJsonDocument::fromJson(completion->buildRequestBody(req, true)).object();
        QCOMPARE(compObj.value(QStringLiteral("stream")).toBool(), true);
        QCOMPARE(compObj.value(QStringLiteral("model")).toString(), QStringLiteral("yandex-8b-wmt26"));
        QVERIFY(compObj.value(QStringLiteral("prompt")).toString().contains(QStringLiteral("Hello")));
    }

    void completionModelRendersPfml3WithCodesGlossaryAndTargetScopedStyle()
    {
        ModelProfiles::Profile profile;
        profile.id = QStringLiteral("plamo-test");
        profile.title = QStringLiteral("PLaMo Test");
        ModelProfiles::TranslateRole role;
        role.alias = profile.id;
        role.wireProtocol = QStringLiteral("completion");
        role.endpoint = QStringLiteral("/v1/completions");
        role.trimsLeadingWhitespace = false;
        role.autoDetectSource = true;
        role.stylesSupported = true;
        role.styles.append({QStringLiteral("default"), QStringLiteral("Standard"), QStringLiteral("Стандартный"), QString(), {}});
        role.styles.append({QStringLiteral("polite"), QStringLiteral("Polite"), QStringLiteral("Вежливый"), QStringLiteral("<|plamo:key|>form<|plamo:val|>polite"), {QStringLiteral("ja")}});
        role.glossarySupported = true;
        role.glossaryHeader = QStringLiteral("<|plamo:tag|>glossary");
        role.glossaryEntryTemplate = QStringLiteral("<|plamo:index|>{source}<|plamo:item|>{target}");
        role.glossarySeparator = QString();
        role.glossaryFooter = QString();
        role.completionPrompt = QStringLiteral("<|plamo:tag|>dataset<|plamo:msg|>translation{glossary_block}<|plamo:tag|>input<|plamo:msg|>{source_text}<|plamo:tag|>output<|plamo:key|>lang<|plamo:"
                                               "val|>{target_code}{style_block}<|plamo:msg|>");
        role.completionPromptWithSource = QStringLiteral("<|plamo:tag|>dataset<|plamo:msg|>translation{glossary_block}<|plamo:tag|>input<|plamo:key|>lang<|plamo:val|>{source_code}<|plamo:msg|>{"
                                                         "source_text}<|plamo:tag|>output<|plamo:key|>lang<|plamo:val|>{target_code}{style_block}<|plamo:msg|>");

        RequestParameter stopParam;
        stopParam.name = QStringLiteral("stop");
        stopParam.order = 1;
        stopParam.kind = RequestValueKind::StringList;
        stopParam.value = QStringList{QStringLiteral("<|plamo:tag|>"), QStringLiteral("<|plamo:bos|>")};
        role.request.append(stopParam);
        profile.roles.insert(QLatin1String(ModelProfiles::kTranslateRole), role);

        auto model = TranslationModel::create(profile);
        QVERIFY(model != nullptr);
        QVERIFY(!model->trimsLeadingWhitespace());

        TranslationRequest reqAuto;
        reqAuto.sourceText = QStringLiteral("Open dashboard");
        reqAuto.sourceLang = QStringLiteral("auto");
        reqAuto.targetLang = QStringLiteral("zh-Hans");
        reqAuto.styleId = QStringLiteral("polite");
        reqAuto.matchedGlossary = {GlossaryEntry{QStringLiteral("dashboard"), QStringLiteral("仪表盘"), QString()}};

        const QJsonObject objAuto = QJsonDocument::fromJson(model->buildRequestBody(reqAuto, true)).object();
        QCOMPARE(objAuto.value(QStringLiteral("prompt")).toString(),
                 QStringLiteral("<|plamo:tag|>dataset<|plamo:msg|>translation<|plamo:tag|>glossary<|plamo:index|>dashboard<|plamo:item|>仪表盘<|plamo:tag|>input<|plamo:msg|>Open "
                                "dashboard<|plamo:tag|>output<|plamo:key|>lang<|plamo:val|>zh-hans<|plamo:msg|>"));
        QCOMPARE(objAuto.value(QStringLiteral("stop")).toArray(), (QJsonArray{QStringLiteral("<|plamo:tag|>"), QStringLiteral("<|plamo:bos|>")}));

        TranslationRequest reqJa;
        reqJa.sourceText = QStringLiteral("Open dashboard");
        reqJa.sourceLang = QStringLiteral("en");
        reqJa.targetLang = QStringLiteral("ja");
        reqJa.styleId = QStringLiteral("polite");
        const QJsonObject objJa = QJsonDocument::fromJson(model->buildRequestBody(reqJa, true)).object();
        QCOMPARE(objJa.value(QStringLiteral("prompt")).toString(),
                 QStringLiteral("<|plamo:tag|>dataset<|plamo:msg|>translation<|plamo:tag|>input<|plamo:key|>lang<|plamo:val|>en<|plamo:msg|>Open "
                                "dashboard<|plamo:tag|>output<|plamo:key|>lang<|plamo:val|>ja<|plamo:key|>form<|plamo:val|>polite<|plamo:msg|>"));

        LocalSseServer server;
        QVERIFY(server.listen());
        server.setHandler([](QTcpSocket *socket) {
            socket->write("HTTP/1.1 200 OK\r\n"
                          "Content-Type: text/event-stream\r\n"
                          "Connection: close\r\n\r\n");
            QJsonObject choice;
            choice.insert(QStringLiteral("text"), QStringLiteral("  indented"));
            QJsonObject root;
            root.insert(QStringLiteral("choices"), QJsonArray{choice});
            socket->write("data: " + QJsonDocument(root).toJson(QJsonDocument::Compact) + "\n\n");
            socket->write("data: [DONE]\n\n");
            socket->flush();
            socket->disconnectFromHost();
        });

        ConnectionConfig conn;
        conn.baseUrl = server.baseUrl();
        conn.modelId = QStringLiteral("plamo-test");
        QString streamed;
        QFuture<TranslationResult> future = model->translateStream(reqJa, conn, [&streamed](const QString &delta) { streamed += delta; });
        QEventLoop loop;
        QFutureWatcher<TranslationResult> watcher;
        connect(&watcher, &QFutureWatcher<TranslationResult>::finished, &loop, &QEventLoop::quit);
        watcher.setFuture(future);
        loop.exec();
        const TranslationResult result = future.result();
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(streamed, QStringLiteral("  indented"));
        QCOMPARE(result.text, QStringLiteral("  indented"));
    }

    void chatModelBuildsMultimodalImageRequestAndStreams()
    {
        ModelProfiles::Profile profile = makeHyMt3Profile();
        auto &role = profile.roles[QLatin1String(ModelProfiles::kTranslateRole)];
        role.visionSupported = true;
        role.imageUserPrompt = QStringLiteral("{glossary_block}{style_block}Translate image into {target_lang}.");
        role.imageUserPromptWithSource = QStringLiteral("{glossary_block}{style_block}Translate {source_lang} image into {target_lang}.");

        auto model = TranslationModel::create(profile);
        QVERIFY(model != nullptr);

        TranslationRequest req;
        req.sourceLang = QStringLiteral("en");
        req.targetLang = QStringLiteral("ru");
        req.imageDataUrl = QStringLiteral("data:image/png;base64,iVBORw0KGgo=");
        req.matchedGlossary = {GlossaryEntry{QStringLiteral("Save"), QStringLiteral("Сохранить"), QString()}};

        const QJsonObject obj = QJsonDocument::fromJson(model->buildRequestBody(req, true)).object();
        const QJsonArray content = obj.value(QStringLiteral("messages")).toArray().at(0).toObject().value(QStringLiteral("content")).toArray();
        QCOMPARE(content.size(), 2);
        QCOMPARE(content.at(0).toObject().value(QStringLiteral("type")).toString(), QStringLiteral("text"));
        QVERIFY(content.at(0).toObject().value(QStringLiteral("text")).toString().contains(QStringLiteral("Save translated into Сохранить")));
        QVERIFY(content.at(0).toObject().value(QStringLiteral("text")).toString().contains(QStringLiteral("Translate English image into Russian.")));
        QCOMPARE(content.at(1).toObject().value(QStringLiteral("type")).toString(), QStringLiteral("image_url"));
        QCOMPARE(content.at(1).toObject().value(QStringLiteral("image_url")).toObject().value(QStringLiteral("url")).toString(), req.imageDataUrl);

        req.sourceLang = QStringLiteral("auto");
        const QJsonObject objAuto = QJsonDocument::fromJson(model->buildRequestBody(req, true)).object();
        const QString autoText =
            objAuto.value(QStringLiteral("messages")).toArray().at(0).toObject().value(QStringLiteral("content")).toArray().at(0).toObject().value(QStringLiteral("text")).toString();
        QVERIFY(autoText.contains(QStringLiteral("Translate image into Russian.")));
    }

    void builtInPlamoAndIndexProfilesRenderExpectedPayloads()
    {
        QString error;
        const QList<ModelProfiles::Profile> builtIn = ModelProfiles::loadBuiltIn(error);
        QVERIFY2(error.isEmpty(), qPrintable(error));

        const ModelProfiles::Profile *plamo = ModelProfiles::find(builtIn, QStringLiteral("plamo-3-translate-8b"));
        QVERIFY(plamo != nullptr);
        auto plamoModel = TranslationModel::create(*plamo);
        QVERIFY(plamoModel != nullptr);
        QVERIFY(!plamoModel->trimsLeadingWhitespace());

        TranslationRequest pReq;
        pReq.sourceText = QStringLiteral("Hello");
        pReq.sourceLang = QStringLiteral("en");
        pReq.targetLang = QStringLiteral("ja");
        pReq.styleId = QStringLiteral("polite");
        pReq.matchedGlossary = {GlossaryEntry{QStringLiteral("Hello"), QStringLiteral("こんにちは"), QString()}};
        const QJsonObject pObj = QJsonDocument::fromJson(plamoModel->buildRequestBody(pReq, true)).object();
        QCOMPARE(pObj.value(QStringLiteral("prompt")).toString(),
                 QStringLiteral("<|plamo:tag|>dataset<|plamo:msg|>translation<|plamo:tag|>glossary<|plamo:index|>Hello<|plamo:item|>こんにちは<|plamo:tag|>input<|plamo:key|>lang<|plamo:val|>en<|"
                                "plamo:msg|>Hello<|plamo:tag|>output<|plamo:key|>lang<|plamo:val|>ja<|plamo:key|>form<|plamo:val|>polite<|plamo:msg|>"));
        QCOMPARE(pObj.value(QStringLiteral("stop")).toArray(), (QJsonArray{QStringLiteral("<|plamo:tag|>"), QStringLiteral("<|plamo:bos|>")}));

        const ModelProfiles::Profile *index = ModelProfiles::find(builtIn, QStringLiteral("index-translate-9b"));
        QVERIFY(index != nullptr);
        auto indexModel = TranslationModel::create(*index);
        QVERIFY(indexModel != nullptr);

        TranslationRequest iReq;
        iReq.sourceLang = QStringLiteral("ja");
        iReq.targetLang = QStringLiteral("ru");
        iReq.imageDataUrl = QStringLiteral("data:image/png;base64,AAAA");
        const QJsonObject iObj = QJsonDocument::fromJson(indexModel->buildRequestBody(iReq, true)).object();
        const QJsonArray content = iObj.value(QStringLiteral("messages")).toArray().at(0).toObject().value(QStringLiteral("content")).toArray();
        QCOMPARE(content.size(), 2);
        QCOMPARE(content.at(1).toObject().value(QStringLiteral("type")).toString(), QStringLiteral("image_url"));
        QVERIFY(content.at(0).toObject().value(QStringLiteral("text")).toString().contains(QStringLiteral("Japanese")));
        QVERIFY(content.at(0).toObject().value(QStringLiteral("text")).toString().contains(QStringLiteral("Russian")));
    }
};

QTEST_MAIN(TestTranslationModels)
#include "test_translation_models.moc"
