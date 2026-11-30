// Rollen-/Rechtekonzept (bediener/technik/admin) mit zentraler Sitzung.
// Accounts liegen gehasht (PBKDF2-HMAC-SHA256, zufaelliger Salt) in accounts.json;
// die Legacy-Rollen-Passwoerter (Env-Override PRINTFARM_PW_*) bleiben als Bootstrap
// kompatibel, solange noch kein Account existiert.
#pragma once

#include <QString>
#include <QList>

class Auth {
public:
    enum Role { None = 0, Operator, Engineer, Admin };

    struct Session {
        Role role = None;
        QString userName;
    };

    struct Account {
        QString userName;
        QString saltHex;   // 16 Byte, hex
        QString hashHex;   // PBKDF2-HMAC-SHA256, hex
        Role role = Operator;
    };

    // Account-Store (accounts.json neben der Anwendung; Pfad fuer Tests umleitbar)
    static QString accountFilePath();
    static void setAccountFilePath(const QString &path);
    static QList<Account> accounts();
    // Legt einen Account an; nur wenn noch keiner existiert (Bootstrap) oder der
    // Aufrufer admin ist. Passwort min. 8 Zeichen, Benutzername eindeutig.
    static bool createAccount(const QString &user, const QString &password, Role role, QString *err);
    // Login gegen den Account-Store; liefert false bei unbekanntem Nutzer/falschem Passwort.
    static bool loginWithAccount(const QString &user, const QString &password);

    // Legacy: Login per Rolle + Passwort (Default-Passwoerter/Env-Override)
    static bool login(Role r, const QString &name, const QString &password);
    static bool passwordOk(Role r, const QString &password);
    static void logout();
    static Role role();
    static QString userName();

    static bool mayEditMasterData();
    static bool mayEditPid();
    static bool mayPlanJobs();
    static bool mayExport();

    // PBKDF2-HMAC-SHA256 (sichtbar fuer Tests)
    static QByteArray pbkdf2Sha256(const QByteArray &password, const QByteArray &salt,
                                   int iterations, int dkLen);

private:
    static Session &session();
    static bool saveAccounts(const QList<Account> &list);
    static QList<Account> loadAccounts();
};
