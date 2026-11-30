# Testzugänge

Beim Start erscheint immer der Login-Dialog (erst danach das Hauptfenster).

## Accounts (empfohlen)

- Accounts werden in `accounts.json` neben der Anwendung gespeichert
  (PBKDF2-HMAC-SHA256, 100.000 Iterationen, zufälliger Salt, kein Klartext).
- **Erster Account:** Solange noch kein Account existiert, kann im Login-Dialog
  über „Account erstellen..." der erste Account angelegt werden — er wird
  automatisch **admin**.
- **Weitere Accounts:** nur als angemeldeter admin (Menü Anmeldung →
  „Account erstellen..."). Passwort min. 8 Zeichen, Benutzername eindeutig.

## Legacy-Bootstrap (nur ohne accounts.json)

| Rolle | Passwort |
| --- | --- |
| Bediener | bediener123 |
| Technik | technik123 |
| Admin | admin123 |

Überschreibbar per Umgebungsvariable `PRINTFARM_PW_BEDIENER`,
`PRINTFARM_PW_TECHNIK`, `PRINTFARM_PW_ADMIN`.
