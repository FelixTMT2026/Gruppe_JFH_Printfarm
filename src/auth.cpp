// Account-Store mit PBKDF2-HMAC-SHA256 + zufaelligem Salt, Legacy-Rollen-Login,
// Sitzung, Rechtepruefungen - siehe auth.h.

#include "auth.h"
#include <QCryptographicHash>
#include <QProcessEnvironment>
#include <QRandomGenerator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDir>

// Legacy-Bootstrap (nur solange kein Account existiert bzw. fuer Tests/Env-Override)
static const char *passwordSalt = "JFH-PrintFarm-v1";
static const char *hashOperatorVorgabe = "d92f90378bf92efeed4d03e530e2157e23e0efad519614e2cdb67dd2979513e8";
static const char *hashEngineerVorgabe = "c3809b75e5f9e215d16c5f79f7a1136a7e7e019a7f5a8143bf0fc1b1fe5bed52";
static const char *hashAdminVorgabe    = "f6442b91a50d78f8d8433ed4c82b8982bade09f07b912ca79f4623dfea0f06c8";

static QString hashPasswordLegacy(const QString &pw)
{
    const QByteArray data = QByteArray(passwordSalt) + pw.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

static QString expectedHashForRole(Auth::Role r)
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    switch (r) {
    case Auth::Operator: {
        const QString overridePw = env.value(QStringLiteral("PRINTFARM_PW_BEDIENER"));
        return overridePw.isEmpty() ? QString::fromLatin1(hashOperatorVorgabe) : hashPasswordLegacy(overridePw);
    }
    case Auth::Engineer: {
        const QString overridePw = env.value(QStringLiteral("PRINTFARM_PW_TECHNIK"));
        return overridePw.isEmpty() ? QString::fromLatin1(hashEngineerVorgabe) : hashPasswordLegacy(overridePw);
    }
    case Auth::Admin: {
        const QString overridePw = env.value(QStringLiteral("PRINTFARM_PW_ADMIN"));
        return overridePw.isEmpty() ? QString::fromLatin1(hashAdminVorgabe) : hashPasswordLegacy(overridePw);
    }
    default: return {};
    }
}

Auth::Session &Auth::session()
{
    static Session s;
    return s;
}

static bool constantTimeCompare(const QByteArray &a, const QByteArray &b)
{
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

// --- Passwort-Hashing: PBKDF2-HMAC-SHA256 ------------------------------------

static QByteArray hmacSha256(const QByteArray &key, const QByteArray &msg)
{
    const int blockSize = 64;
    QByteArray k = key;
    if (k.size() > blockSize)
        k = QCryptographicHash::hash(k, QCryptographicHash::Sha256);
    k = k.leftJustified(blockSize, '\0');
    QByteArray ipad(blockSize, '\x36'), opad(blockSize, '\x5c');
    for (int i = 0; i < blockSize; ++i) {
        ipad[i] = char(quint8(ipad[i]) ^ quint8(k[i]));
        opad[i] = char(quint8(opad[i]) ^ quint8(k[i]));
    }
    return QCryptographicHash::hash(opad + QCryptographicHash::hash(ipad + msg, QCryptographicHash::Sha256),
                                     QCryptographicHash::Sha256);
}

QByteArray Auth::pbkdf2Sha256(const QByteArray &password, const QByteArray &salt, int iterations, int dkLen)
{
    QByteArray out;
    quint32 block = 1;
    while (out.size() < dkLen) {
        QByteArray be;
        be.resize(4);
        for (int i = 0; i < 4; ++i)
            be[3 - i] = char((block >> (8 * i)) & 0xFF);
        QByteArray u = hmacSha256(password, salt + be);
        QByteArray t = u;
        for (int i = 1; i < iterations; ++i) {
            u = hmacSha256(password, u);
            for (int j = 0; j < t.size(); ++j)
                t[j] = char(quint8(t[j]) ^ quint8(u[j]));
        }
        out += t;
        ++block;
    }
    return out.left(dkLen);
}

// --- Account-Store -----------------------------------------------------------

static QString g_accountFile;

QString Auth::accountFilePath()
{
    if (!g_accountFile.isEmpty())
        return g_accountFile;
    return QCoreApplication::applicationDirPath() + QStringLiteral("/accounts.json");
}

void Auth::setAccountFilePath(const QString &path) { g_accountFile = path; }

QList<Auth::Account> Auth::loadAccounts()
{
    QList<Account> list;
    QFile f(accountFilePath());
    if (!f.open(QIODevice::ReadOnly))
        return list;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    for (const auto &v : doc.object()[QStringLiteral("accounts")].toArray()) {
        const QJsonObject o = v.toObject();
        Account a;
        a.userName = o[QStringLiteral("user")].toString();
        a.saltHex = o[QStringLiteral("salt")].toString();
        a.hashHex = o[QStringLiteral("hash")].toString();
        const QString r = o[QStringLiteral("role")].toString();
        a.role = r == QLatin1String("admin") ? Admin : r == QLatin1String("engineer") ? Engineer : Operator;
        if (!a.userName.isEmpty() && !a.saltHex.isEmpty() && !a.hashHex.isEmpty())
            list.append(a);
    }
    return list;
}

QList<Auth::Account> Auth::accounts() { return loadAccounts(); }

bool Auth::saveAccounts(const QList<Account> &list)
{
    QJsonArray arr;
    for (const auto &a : list) {
        const char *r = a.role == Admin ? "admin" : a.role == Engineer ? "engineer" : "operator";
        arr.append(QJsonObject{{QStringLiteral("user"), a.userName},
                               {QStringLiteral("salt"), a.saltHex},
                               {QStringLiteral("hash"), a.hashHex},
                               {QStringLiteral("role"), QLatin1String(r)}});
    }
    QFile f(accountFilePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QJsonDocument(QJsonObject{{QStringLiteral("accounts"), arr}}).toJson(QJsonDocument::Compact));
    // Datei nur fuer den Owner lesbar/schreibbar halten (best effort, plattformabhaengig)
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return true;
}

bool Auth::createAccount(const QString &user, const QString &password, Role role, QString *err)
{
    const QString u = user.trimmed();
    if (u.isEmpty()) { if (err) *err = QStringLiteral("Benutzername darf nicht leer sein."); return false; }
    if (password.size() < 8) { if (err) *err = QStringLiteral("Passwort muss mindestens 8 Zeichen haben."); return false; }
    const QList<Account> list = loadAccounts();
    if (!list.isEmpty() && session().role != Admin) {
        if (err) *err = QStringLiteral("Nur admin darf weitere Accounts anlegen.");
        return false;
    }
    for (const auto &a : list)
        if (a.userName == u) { if (err) *err = QStringLiteral("Benutzername existiert bereits."); return false; }
    QByteArray salt(16, '\0');
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32*>(salt.data()), salt.size() / 4);
    Account a;
    a.userName = u;
    a.saltHex = QString::fromLatin1(salt.toHex());
    a.hashHex = QString::fromLatin1(pbkdf2Sha256(password.toUtf8(), salt, 100000, 32).toHex());
    a.role = list.isEmpty() ? Admin : role;   // erster Account ist immer admin (Bootstrap)
    QList<Account> neu = list;
    neu.append(a);
    if (!saveAccounts(neu)) { if (err) *err = QStringLiteral("accounts.json nicht schreibbar."); return false; }
    return true;
}

bool Auth::loginWithAccount(const QString &user, const QString &password)
{
    const QList<Account> list = loadAccounts();
    if (list.isEmpty()) {
        // Bootstrap ohne Account-Datei: Legacy-Rollen-Passwoerter (siehe Doku)
        return false;
    }
    for (const auto &a : list) {
        if (a.userName != user.trimmed())
            continue;
        const QByteArray salt = QByteArray::fromHex(a.saltHex.toLatin1());
        const QByteArray expected = QByteArray::fromHex(a.hashHex.toLatin1());
        const QByteArray got = pbkdf2Sha256(password.toUtf8(), salt, 100000, expected.size());
        if (constantTimeCompare(got, expected)) {
            session().role = a.role;
            session().userName = a.userName;
            return true;
        }
        return false;   // Nutzer gefunden, Passwort falsch
    }
    return false;
}

// --- Legacy-Login + Rechte ----------------------------------------------------

bool Auth::passwordOk(Role r, const QString &password)
{
    if (r == None) return false;
    const QByteArray a = hashPasswordLegacy(password).toLatin1();
    const QByteArray b = expectedHashForRole(r).toLatin1();
    return constantTimeCompare(a, b);
}

bool Auth::login(Role r, const QString &name, const QString &password)
{
    if (r == None || !passwordOk(r, password))
        return false;
    session().role = r;
    session().userName = name;
    return true;
}
void Auth::logout() { session() = Session{}; }
Auth::Role Auth::role() { return session().role; }
QString Auth::userName() { return session().userName; }

bool Auth::mayEditMasterData() { return session().role == Admin; }
bool Auth::mayEditPid() { return session().role == Engineer || session().role == Admin; }
bool Auth::mayPlanJobs() { return session().role == Engineer || session().role == Admin; }
bool Auth::mayExport() { return session().role != None; }
