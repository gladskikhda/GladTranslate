#include "core/LanguageCatalog.h"

#include <QHash>

namespace gladtranslate {

namespace {

const QList<LanguageInfo> &catalogEntries()
{
    static const QList<LanguageInfo> entries = {
        {QStringLiteral("af"), QStringLiteral("Afrikaans"), QStringLiteral("Африкаанс")},
        {QStringLiteral("am"), QStringLiteral("Amharic"), QStringLiteral("Амхарский")},
        {QStringLiteral("ar"), QStringLiteral("Arabic"), QStringLiteral("Арабский")},
        {QStringLiteral("as"), QStringLiteral("Assamese"), QStringLiteral("Ассамский")},
        {QStringLiteral("az"), QStringLiteral("Azerbaijani"), QStringLiteral("Азербайджанский")},
        {QStringLiteral("ba"), QStringLiteral("Bashkir"), QStringLiteral("Башкирский")},
        {QStringLiteral("be"), QStringLiteral("Belarusian"), QStringLiteral("Белорусский")},
        {QStringLiteral("bg"), QStringLiteral("Bulgarian"), QStringLiteral("Болгарский")},
        {QStringLiteral("bn"), QStringLiteral("Bengali"), QStringLiteral("Бенгальский")},
        {QStringLiteral("bo"), QStringLiteral("Tibetan"), QStringLiteral("Тибетский")},
        {QStringLiteral("bs"), QStringLiteral("Bosnian"), QStringLiteral("Боснийский")},
        {QStringLiteral("ca"), QStringLiteral("Catalan"), QStringLiteral("Каталанский")},
        {QStringLiteral("ceb"), QStringLiteral("Cebuano"), QStringLiteral("Себуанский")},
        {QStringLiteral("ckb"), QStringLiteral("Central Kurdish"), QStringLiteral("Центральный курдский")},
        {QStringLiteral("cs"), QStringLiteral("Czech"), QStringLiteral("Чешский")},
        {QStringLiteral("cv"), QStringLiteral("Chuvash"), QStringLiteral("Чувашский")},
        {QStringLiteral("cy"), QStringLiteral("Welsh"), QStringLiteral("Валлийский")},
        {QStringLiteral("da"), QStringLiteral("Danish"), QStringLiteral("Датский")},
        {QStringLiteral("de"), QStringLiteral("German"), QStringLiteral("Немецкий")},
        {QStringLiteral("el"), QStringLiteral("Greek"), QStringLiteral("Греческий")},
        {QStringLiteral("en"), QStringLiteral("English"), QStringLiteral("Английский")},
        {QStringLiteral("eo"), QStringLiteral("Esperanto"), QStringLiteral("Эсперанто")},
        {QStringLiteral("es"), QStringLiteral("Spanish"), QStringLiteral("Испанский")},
        {QStringLiteral("et"), QStringLiteral("Estonian"), QStringLiteral("Эстонский")},
        {QStringLiteral("eu"), QStringLiteral("Basque"), QStringLiteral("Баскский")},
        {QStringLiteral("fa"), QStringLiteral("Persian"), QStringLiteral("Персидский")},
        {QStringLiteral("fi"), QStringLiteral("Finnish"), QStringLiteral("Финский")},
        {QStringLiteral("fil"), QStringLiteral("Filipino"), QStringLiteral("Филиппинский")},
        {QStringLiteral("fr"), QStringLiteral("French"), QStringLiteral("Французский")},
        {QStringLiteral("ga"), QStringLiteral("Irish"), QStringLiteral("Ирландский")},
        {QStringLiteral("gd"), QStringLiteral("Scottish Gaelic"), QStringLiteral("Шотландский гэльский")},
        {QStringLiteral("gl"), QStringLiteral("Galician"), QStringLiteral("Галисийский")},
        {QStringLiteral("gu"), QStringLiteral("Gujarati"), QStringLiteral("Гуджарати")},
        {QStringLiteral("ha"), QStringLiteral("Hausa"), QStringLiteral("Хауса")},
        {QStringLiteral("he"), QStringLiteral("Hebrew"), QStringLiteral("Иврит")},
        {QStringLiteral("hi"), QStringLiteral("Hindi"), QStringLiteral("Хинди")},
        {QStringLiteral("hr"), QStringLiteral("Croatian"), QStringLiteral("Хорватский")},
        {QStringLiteral("ht"), QStringLiteral("Haitian Creole"), QStringLiteral("Гаитянский креольский")},
        {QStringLiteral("hu"), QStringLiteral("Hungarian"), QStringLiteral("Венгерский")},
        {QStringLiteral("hy"), QStringLiteral("Armenian"), QStringLiteral("Армянский")},
        {QStringLiteral("id"), QStringLiteral("Indonesian"), QStringLiteral("Индонезийский")},
        {QStringLiteral("ig"), QStringLiteral("Igbo"), QStringLiteral("Игбо")},
        {QStringLiteral("is"), QStringLiteral("Icelandic"), QStringLiteral("Исландский")},
        {QStringLiteral("it"), QStringLiteral("Italian"), QStringLiteral("Итальянский")},
        {QStringLiteral("ja"), QStringLiteral("Japanese"), QStringLiteral("Японский")},
        {QStringLiteral("jv"), QStringLiteral("Javanese"), QStringLiteral("Яванский")},
        {QStringLiteral("ka"), QStringLiteral("Georgian"), QStringLiteral("Грузинский")},
        {QStringLiteral("kk"), QStringLiteral("Kazakh"), QStringLiteral("Казахский")},
        {QStringLiteral("kk-Cyrl"), QStringLiteral("Kazakh (Cyrillic)"), QStringLiteral("Казахский (кириллица)")},
        {QStringLiteral("km"), QStringLiteral("Khmer"), QStringLiteral("Кхмерский")},
        {QStringLiteral("kn"), QStringLiteral("Kannada"), QStringLiteral("Каннада")},
        {QStringLiteral("ko"), QStringLiteral("Korean"), QStringLiteral("Корейский")},
        {QStringLiteral("ku"), QStringLiteral("Kurdish"), QStringLiteral("Курдский")},
        {QStringLiteral("ky"), QStringLiteral("Kyrgyz"), QStringLiteral("Киргизский")},
        {QStringLiteral("la"), QStringLiteral("Latin"), QStringLiteral("Латинский")},
        {QStringLiteral("lb"), QStringLiteral("Luxembourgish"), QStringLiteral("Люксембургский")},
        {QStringLiteral("lo"), QStringLiteral("Lao"), QStringLiteral("Лаосский")},
        {QStringLiteral("lt"), QStringLiteral("Lithuanian"), QStringLiteral("Литовский")},
        {QStringLiteral("lv"), QStringLiteral("Latvian"), QStringLiteral("Латышский")},
        {QStringLiteral("mg"), QStringLiteral("Malagasy"), QStringLiteral("Малагасийский")},
        {QStringLiteral("mi"), QStringLiteral("Maori"), QStringLiteral("Маори")},
        {QStringLiteral("mk"), QStringLiteral("Macedonian"), QStringLiteral("Македонский")},
        {QStringLiteral("ml"), QStringLiteral("Malayalam"), QStringLiteral("Малаялам")},
        {QStringLiteral("mn"), QStringLiteral("Mongolian"), QStringLiteral("Монгольский")},
        {QStringLiteral("mn-Cyrl"), QStringLiteral("Mongolian (Cyrillic)"), QStringLiteral("Монгольский (кириллица)")},
        {QStringLiteral("mr"), QStringLiteral("Marathi"), QStringLiteral("Маратхи")},
        {QStringLiteral("ms"), QStringLiteral("Malay"), QStringLiteral("Малайский")},
        {QStringLiteral("mt"), QStringLiteral("Maltese"), QStringLiteral("Мальтийский")},
        {QStringLiteral("my"), QStringLiteral("Burmese"), QStringLiteral("Бирманский")},
        {QStringLiteral("ne"), QStringLiteral("Nepali"), QStringLiteral("Непальский")},
        {QStringLiteral("nl"), QStringLiteral("Dutch"), QStringLiteral("Нидерландский")},
        {QStringLiteral("no"), QStringLiteral("Norwegian"), QStringLiteral("Норвежский")},
        {QStringLiteral("nb"), QStringLiteral("Norwegian Bokmål"), QStringLiteral("Норвежский (букмол)")},
        {QStringLiteral("nn"), QStringLiteral("Norwegian Nynorsk"), QStringLiteral("Норвежский (нюнорск)")},
        {QStringLiteral("ny"), QStringLiteral("Chichewa"), QStringLiteral("Чичева")},
        {QStringLiteral("or"), QStringLiteral("Odia"), QStringLiteral("Ория")},
        {QStringLiteral("pa"), QStringLiteral("Punjabi"), QStringLiteral("Панджаби")},
        {QStringLiteral("pl"), QStringLiteral("Polish"), QStringLiteral("Польский")},
        {QStringLiteral("ps"), QStringLiteral("Pashto"), QStringLiteral("Пушту")},
        {QStringLiteral("pt"), QStringLiteral("Portuguese"), QStringLiteral("Португальский")},
        {QStringLiteral("pt-BR"), QStringLiteral("Portuguese (Brazil)"), QStringLiteral("Португальский (Бразилия)")},
        {QStringLiteral("pt-PT"), QStringLiteral("Portuguese (Portugal)"), QStringLiteral("Португальский (Португалия)")},
        {QStringLiteral("ro"), QStringLiteral("Romanian"), QStringLiteral("Румынский")},
        {QStringLiteral("ru"), QStringLiteral("Russian"), QStringLiteral("Русский")},
        {QStringLiteral("rw"), QStringLiteral("Kinyarwanda"), QStringLiteral("Киньяруанда")},
        {QStringLiteral("sa"), QStringLiteral("Sanskrit"), QStringLiteral("Санскрит")},
        {QStringLiteral("sd"), QStringLiteral("Sindhi"), QStringLiteral("Синдхи")},
        {QStringLiteral("si"), QStringLiteral("Sinhala"), QStringLiteral("Сингальский")},
        {QStringLiteral("sk"), QStringLiteral("Slovak"), QStringLiteral("Словацкий")},
        {QStringLiteral("sl"), QStringLiteral("Slovenian"), QStringLiteral("Словенский")},
        {QStringLiteral("sm"), QStringLiteral("Samoan"), QStringLiteral("Самоанский")},
        {QStringLiteral("sn"), QStringLiteral("Shona"), QStringLiteral("Шона")},
        {QStringLiteral("so"), QStringLiteral("Somali"), QStringLiteral("Сомалийский")},
        {QStringLiteral("sq"), QStringLiteral("Albanian"), QStringLiteral("Албанский")},
        {QStringLiteral("sr"), QStringLiteral("Serbian"), QStringLiteral("Сербский")},
        {QStringLiteral("st"), QStringLiteral("Southern Sotho"), QStringLiteral("Сесото")},
        {QStringLiteral("su"), QStringLiteral("Sundanese"), QStringLiteral("Сунданский")},
        {QStringLiteral("sv"), QStringLiteral("Swedish"), QStringLiteral("Шведский")},
        {QStringLiteral("sw"), QStringLiteral("Swahili"), QStringLiteral("Суахили")},
        {QStringLiteral("ta"), QStringLiteral("Tamil"), QStringLiteral("Тамильский")},
        {QStringLiteral("te"), QStringLiteral("Telugu"), QStringLiteral("Телугу")},
        {QStringLiteral("tg"), QStringLiteral("Tajik"), QStringLiteral("Таджикский")},
        {QStringLiteral("th"), QStringLiteral("Thai"), QStringLiteral("Тайский")},
        {QStringLiteral("tk"), QStringLiteral("Turkmen"), QStringLiteral("Туркменский")},
        {QStringLiteral("tl"), QStringLiteral("Tagalog"), QStringLiteral("Тагальский")},
        {QStringLiteral("tr"), QStringLiteral("Turkish"), QStringLiteral("Турецкий")},
        {QStringLiteral("tt"), QStringLiteral("Tatar"), QStringLiteral("Татарский")},
        {QStringLiteral("ug"), QStringLiteral("Uyghur"), QStringLiteral("Уйгурский")},
        {QStringLiteral("uk"), QStringLiteral("Ukrainian"), QStringLiteral("Украинский")},
        {QStringLiteral("ur"), QStringLiteral("Urdu"), QStringLiteral("Урду")},
        {QStringLiteral("uz"), QStringLiteral("Uzbek"), QStringLiteral("Узбекский")},
        {QStringLiteral("vi"), QStringLiteral("Vietnamese"), QStringLiteral("Вьетнамский")},
        {QStringLiteral("war"), QStringLiteral("Waray"), QStringLiteral("Варайский")},
        {QStringLiteral("xh"), QStringLiteral("Xhosa"), QStringLiteral("Коса")},
        {QStringLiteral("yi"), QStringLiteral("Yiddish"), QStringLiteral("Идиш")},
        {QStringLiteral("yo"), QStringLiteral("Yoruba"), QStringLiteral("Йоруба")},
        {QStringLiteral("yue"), QStringLiteral("Cantonese"), QStringLiteral("Кантонский")},
        {QStringLiteral("zh"), QStringLiteral("Chinese"), QStringLiteral("Китайский")},
        {QStringLiteral("zh-Hans"), QStringLiteral("Chinese (Simplified)"), QStringLiteral("Китайский (упрощённый)")},
        {QStringLiteral("zh-Hant"), QStringLiteral("Chinese (Traditional)"), QStringLiteral("Китайский (традиционный)")},
        {QStringLiteral("zh-CN"), QStringLiteral("Chinese (Simplified)"), QStringLiteral("Китайский (упрощённый)")},
        {QStringLiteral("zh-TR"), QStringLiteral("Traditional Chinese"), QStringLiteral("Традиционный китайский")},
        {QStringLiteral("zh-TW"), QStringLiteral("Chinese (Traditional)"), QStringLiteral("Китайский (традиционный)")},
        {QStringLiteral("zu"), QStringLiteral("Zulu"), QStringLiteral("Зулу")},
    };
    return entries;
}

const QHash<QString, const LanguageInfo *> &catalogIndex()
{
    static const QHash<QString, const LanguageInfo *> index = [] {
        QHash<QString, const LanguageInfo *> map;
        const QList<LanguageInfo> &entries = catalogEntries();
        map.reserve(entries.size());
        for (const LanguageInfo &entry : entries)
            map.insert(entry.code.toLower(), &entry);
        return map;
    }();
    return index;
}

}  // namespace

const QList<LanguageInfo> &LanguageCatalog::all()
{
    return catalogEntries();
}

const LanguageInfo *LanguageCatalog::find(const QString &code)
{
    const QString key = code.trimmed().toLower();
    if (key.isEmpty())
        return nullptr;
    const auto it = catalogIndex().constFind(key);
    return it == catalogIndex().constEnd() ? nullptr : it.value();
}

QString LanguageCatalog::nameFor(const QString &code, const QString &uiLang)
{
    const LanguageInfo *info = find(code);
    if (!info)
        return code;
    if (uiLang.startsWith(QLatin1String("ru"), Qt::CaseInsensitive) && !info->russianName.isEmpty())
        return info->russianName;
    return info->englishName;
}

QString LanguageCatalog::englishNameFor(const QString &code)
{
    const LanguageInfo *info = find(code);
    return info ? info->englishName : code;
}

QString LanguageCatalog::russianNameFor(const QString &code)
{
    const LanguageInfo *info = find(code);
    return info ? info->russianName : code;
}

}  // namespace gladtranslate
