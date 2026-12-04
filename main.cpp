#define _CRT_SECURE_NO_DEPRECATE
#define _WIN32_WINNT 0x0501
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <winscard.h>
#include <wininet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "winscard.lib")
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "comctl32.lib")

#define IDC_CMB_PROFILE     101
#define IDC_EDT_PIN         102
#define IDC_BTN_UNLOCK_PIN  103
#define IDC_EDT_PUK         104
#define IDC_BTN_UNLOCK_PUK  105
#define IDC_BTN_CONNECT     106
#define IDC_BTN_GETPUB      107
#define IDC_EDT_PUBKEY      108
#define IDC_EDT_ADDRESS     109
#define IDC_EDT_DEST        110
#define IDC_EDT_AMOUNT      111
#define IDC_EDT_FEE         112
#define IDC_BTN_FETCH_UTXO  113
#define IDC_EDT_UTXO_TXID   114
#define IDC_EDT_UTXO_VOUT   115
#define IDC_EDT_UTXO_SATS   116
#define IDC_CMB_NODE        117
#define IDC_EDT_DIGEST      118
#define IDC_CHK_BROADCAST   119
#define IDC_BTN_SIGN_SEND   120
#define IDC_EDT_LOG         121
#define IDC_BTN_AUTO_ALL    122
#define IDC_CMB_SLOT        123
#define IDC_CMB_LANG        124

enum AppLang {
    LANG_FR = 0,
    LANG_EN = 1,
    LANG_DE = 2,
    LANG_IT = 3,
    LANG_ES = 4,
    LANG_PT = 5,
    LANG_COUNT = 6
};

enum MsgId {
    MSG_BANNER = 0,
    MSG_UI_HINT,
    MSG_UI_SLOT_SEL,
    MSG_UI_LANG_SEL,
    MSG_UI_PROFILE_SEL,
    MSG_AUTO_START,
    MSG_PCSC_CTX_ERR,
    MSG_PCSC_NO_READER,
    MSG_PCSC_CONNECTING,
    MSG_PCSC_CONN_ERR,
    MSG_CARD_CONNECTED,
    MSG_PIN_NO_CARD,
    MSG_PIN_LEN_ERR,
    MSG_PIN_STATUS,
    MSG_PIN_FAIL,
    MSG_PIN_STOP_PUBKEY,
    MSG_PIN_STOP_SIGN,
    MSG_PUK_NO_CARD,
    MSG_PUK_LEN_ERR,
    MSG_PUK_STATUS,
    MSG_APDU_NO_CARD,
    MSG_APDU_XMIT_ERR,
    MSG_APDU_SHORT_ERR,
    MSG_GET_PUBKEY,
    MSG_PUBKEY_APDU_ERR,
    MSG_PUBKEY_SW_ERR,
    MSG_PUBKEY_FMT_ERR,
    MSG_PUBKEY_OK,
    MSG_KEY_DBG,
    MSG_ADDR_DERIVED,
    MSG_UTXO_NO_ADDR,
    MSG_UTXO_HTTP_ERR,
    MSG_UTXO_RESP,
    MSG_UTXO_NONE,
    MSG_UTXO_FOUND,
    MSG_UTXO_AUTO_DEST,
    MSG_UTXO_AUTO_AMT,
    MSG_UTXO_AUTO_SIGN,
    MSG_TX_SUM_ERR,
    MSG_TX_PLAN,
    MSG_TX_CHANGE_ACTIVE,
    MSG_TX_CHANGE_NONE,
    MSG_SIGHASH_AUTO,
    MSG_SIGHASH_STOP,
    MSG_SIGHASH_MANUAL,
    MSG_SIGN_SEND_DIGEST,
    MSG_SIGN_CHUNK,
    MSG_SIGN_FINAL_ERR,
    MSG_SIG_BUF,
    MSG_SIG_DER_OK,
    MSG_SIG_DER_WARN,
    MSG_SIG_EXTRACTED,
    MSG_LOW_S_APPLIED,
    MSG_SIG_DER_HEX,
    MSG_RAW_TX_HEX,
    MSG_INOUT_AUTO_DEST,
    MSG_INOUT_AUTO_AMT,
    MSG_BCAST_POST,
    MSG_BCAST_HTTP_ERR,
    MSG_BCAST_RESP,
    MSG_CYCLE_DONE,
    MSG_COUNT
};

struct FaucetAppState {
    SCARDCONTEXT hContext;
    SCARDHANDLE  hCard;
    DWORD        dwActiveProtocol;
    BOOL         bConnected;
    BOOL         bPinVerified;
    BYTE         keySlot;
    AppLang      lang;
    BYTE         pubkeyUncomp[65];
    DWORD        pubkeyUncompLen;
    BYTE         pubkeyComp[33];
    BOOL         hasPubkeyComp;
    BYTE         pubKeyHash160[20];
    BOOL         hasHash160;
    char         address[128];
    BOOL         hasUtxo;
};

static FaucetAppState g_app;
static HWND g_hWnd = NULL;

static void ExecuteSignAndSendFromUI();
static BOOL FetchUtxoForAddress();
static BOOL ReadPublicKeyFromCard(BOOL autoSignOnUtxo);
static void AppendLogMsg(MsgId id, ...);

static const char* GetMsgTemplate(MsgId id) {
    static const char* kMsgs[MSG_COUNT][LANG_COUNT] = {
        /* MSG_BANNER */
        {
            "[VEXRIUM SCOS v2.3] -- Journal de Communication Live & Debug --",
            "[VEXRIUM SCOS v2.3] -- Live Communication & Debug Log --",
            "[VEXRIUM SCOS v2.3] -- Live-Kommunikations- & Debug-Protokoll --",
            "[VEXRIUM SCOS v2.3] -- Log di Comunicazione Live & Debug --",
            "[VEXRIUM SCOS v2.3] -- Registro de Comunicacion Live y Debug --",
            "[VEXRIUM SCOS v2.3] -- Log de Comunicacao Live e Debug --"
        },
        /* MSG_UI_HINT */
        {
            "[UI] Slot selectionnable (00..0F) | 'Auto Complet' ou 'Connexion Carte' lance le cycle",
            "[UI] Selectable slot (00..0F) | 'Auto Complete' or 'Connect Card' starts the cycle",
            "[UI] Slot waehlbar (00..0F) | 'Auto Komplett' oder 'Karte verbinden' startet den Zyklus",
            "[UI] Slot selezionabile (00..0F) | 'Auto Completo' o 'Connetti Carta' avvia il ciclo",
            "[UI] Slot seleccionable (00..0F) | 'Auto Completo' o 'Conectar Tarjeta' inicia el ciclo",
            "[UI] Slot selecionavel (00..0F) | 'Auto Completo' ou 'Conectar Cartao' inicia o ciclo"
        },
        /* MSG_UI_SLOT_SEL */
        {
            "[UI] Slot selectionne : %02X",
            "[UI] Selected slot: %02X",
            "[UI] Gewaehlter Slot: %02X",
            "[UI] Slot selezionato: %02X",
            "[UI] Slot seleccionado: %02X",
            "[UI] Slot selecionado: %02X"
        },
        /* MSG_UI_LANG_SEL */
        {
            "[UI] Langue selectionnee : %s",
            "[UI] Selected language: %s",
            "[UI] Gewaehlte Sprache: %s",
            "[UI] Lingua selezionata: %s",
            "[UI] Idioma seleccionado: %s",
            "[UI] Idioma selecionado: %s"
        },
        /* MSG_UI_PROFILE_SEL */
        {
            "[UI] Selection du profil : %s",
            "[UI] Profile selected: %s",
            "[UI] Profil ausgewaehlt: %s",
            "[UI] Profilo selezionato: %s",
            "[UI] Perfil seleccionado: %s",
            "[UI] Perfil selecionado: %s"
        },
        /* MSG_AUTO_START */
        {
            "[GENERAL] Demarrage du flux automatique complet sur slot=%02X...",
            "[GENERAL] Starting full automatic workflow on slot=%02X...",
            "[ALLGEMEIN] Starte vollautomatischen Ablauf auf Slot=%02X...",
            "[GENERALE] Avvio del flusso automatico completo sullo slot=%02X...",
            "[GENERAL] Iniciando flujo automatico completo en slot=%02X...",
            "[GERAL] Iniciando fluxo automatico completo no slot=%02X..."
        },
        /* MSG_PCSC_CTX_ERR */
        {
            "[ERREUR PC/SC] SCardEstablishContext : 0x%08lX",
            "[PC/SC ERROR] SCardEstablishContext: 0x%08lX",
            "[PC/SC-FEHLER] SCardEstablishContext: 0x%08lX",
            "[ERRORE PC/SC] SCardEstablishContext: 0x%08lX",
            "[ERROR PC/SC] SCardEstablishContext: 0x%08lX",
            "[ERRO PC/SC] SCardEstablishContext: 0x%08lX"
        },
        /* MSG_PCSC_NO_READER */
        {
            "[ERREUR PC/SC] Aucun lecteur de carte detecte.",
            "[PC/SC ERROR] No smart card reader detected.",
            "[PC/SC-FEHLER] Kein Kartenleser erkannt.",
            "[ERRORE PC/SC] Nessun lettore di smart card rilevato.",
            "[ERROR PC/SC] No se detecto ningun lector de tarjetas.",
            "[ERRO PC/SC] Nenhum leitor de cartao detectado."
        },
        /* MSG_PCSC_CONNECTING */
        {
            "[PC/SC] Connexion au lecteur : %s",
            "[PC/SC] Connecting to reader: %s",
            "[PC/SC] Verbinde mit Leser: %s",
            "[PC/SC] Connessione al lettore: %s",
            "[PC/SC] Conectando al lector: %s",
            "[PC/SC] Conectando ao leitor: %s"
        },
        /* MSG_PCSC_CONN_ERR */
        {
            "[ERREUR PC/SC] SCardConnect : 0x%08lX",
            "[PC/SC ERROR] SCardConnect: 0x%08lX",
            "[PC/SC-FEHLER] SCardConnect: 0x%08lX",
            "[ERRORE PC/SC] SCardConnect: 0x%08lX",
            "[ERROR PC/SC] SCardConnect: 0x%08lX",
            "[ERRO PC/SC] SCardConnect: 0x%08lX"
        },
        /* MSG_CARD_CONNECTED */
        {
            "[SUCCESS] Carte connectee ! (Protocole T=%lu)",
            "[SUCCESS] Card connected! (Protocol T=%lu)",
            "[ERFOLG] Karte verbunden! (Protokoll T=%lu)",
            "[SUCCESSO] Carta connessa! (Protocollo T=%lu)",
            "[EXITO] Tarjeta conectada! (Protocolo T=%lu)",
            "[SUCESSO] Cartao conectado! (Protocolo T=%lu)"
        },
        /* MSG_PIN_NO_CARD */
        {
            "[ERREUR PIN] Aucune carte connectee.",
            "[PIN ERROR] No card connected.",
            "[PIN-FEHLER] Keine Karte verbunden.",
            "[ERRORE PIN] Nessuna carta connessa.",
            "[ERROR PIN] Ninguna tarjeta conectada.",
            "[ERRO PIN] Nenhum cartao conectado."
        },
        /* MSG_PIN_LEN_ERR */
        {
            "[ERREUR PIN] PIN invalide (4 a 16 caracteres attendus). Corrigez le champ PIN puis reessayez.",
            "[PIN ERROR] Invalid PIN (4 to 16 chars expected). Fix the PIN field and retry.",
            "[PIN-FEHLER] Ungueltige PIN (4 bis 16 Zeichen erwartet). PIN korrigieren und erneut versuchen.",
            "[ERRORE PIN] PIN non valido (attesi da 4 a 16 caratteri). Correggi il campo PIN e riprova.",
            "[ERROR PIN] PIN no valido (se esperan de 4 a 16 caracteres). Corrige el PIN y reintenta.",
            "[ERRO PIN] PIN invalido (esperados de 4 a 16 caracteres). Corrija o PIN e tente novamente."
        },
        /* MSG_PIN_STATUS */
        {
            "< [RESP] PIN Statut : %02X %02X",
            "< [RESP] PIN Status: %02X %02X",
            "< [RESP] PIN-Status: %02X %02X",
            "< [RESP] Stato PIN: %02X %02X",
            "< [RESP] Estado PIN: %02X %02X",
            "< [RESP] Status PIN: %02X %02X"
        },
        /* MSG_PIN_FAIL */
        {
            "[ERREUR PIN] Echec verification PIN (SW=%02X %02X). Verifiez le PIN et cliquez sur Unlock PIN.",
            "[PIN ERROR] PIN verification failed (SW=%02X %02X). Check PIN and click Unlock PIN.",
            "[PIN-FEHLER] PIN-Pruefung fehlgeschlagen (SW=%02X %02X). PIN pruefen und Unlock PIN klicken.",
            "[ERRORE PIN] Verifica PIN fallita (SW=%02X %02X). Controlla il PIN e clicca Unlock PIN.",
            "[ERROR PIN] Fallo de verificacion PIN (SW=%02X %02X). Revisa el PIN y pulsa Unlock PIN.",
            "[ERRO PIN] Falha na verificacao do PIN (SW=%02X %02X). Verifique o PIN e clique em Unlock PIN."
        },
        /* MSG_PIN_STOP_PUBKEY */
        {
            "[INFO] Lecture cle publique interrompue : PIN non valide.",
            "[INFO] Public key read aborted: PIN not verified.",
            "[INFO] Lesen des oeffentlichen Schluessels abgebrochen: PIN nicht gueltig.",
            "[INFO] Lettura chiave pubblica interrotta: PIN non valido.",
            "[INFO] Lectura de clave publica detenida: PIN no valido.",
            "[INFO] Leitura da chave publica interrompida: PIN invalido."
        },
        /* MSG_PIN_STOP_SIGN */
        {
            "[ERREUR SIGNATURE] PIN non valide.",
            "[SIGN ERROR] PIN not verified.",
            "[SIGNATUR-FEHLER] PIN nicht gueltig.",
            "[ERRORE FIRMA] PIN non valido.",
            "[ERROR FIRMA] PIN no valido.",
            "[ERRO ASSINATURA] PIN invalido."
        },
        /* MSG_PUK_NO_CARD */
        {
            "[ERREUR PUK] Aucune carte connectee.",
            "[PUK ERROR] No card connected.",
            "[PUK-FEHLER] Keine Karte verbunden.",
            "[ERRORE PUK] Nessuna carta connessa.",
            "[ERROR PUK] Ninguna tarjeta conectada.",
            "[ERRO PUK] Nenhum cartao conectado."
        },
        /* MSG_PUK_LEN_ERR */
        {
            "[ERREUR PUK] PUK invalide (8 chiffres attendus).",
            "[PUK ERROR] Invalid PUK (8 digits expected).",
            "[PUK-FEHLER] Ungueltige PUK (8 Ziffern erwartet).",
            "[ERRORE PUK] PUK non valido (attese 8 cifre).",
            "[ERROR PUK] PUK no valido (se esperan 8 digitos).",
            "[ERRO PUK] PUK invalido (esperados 8 digitos)."
        },
        /* MSG_PUK_STATUS */
        {
            "< [RESP] PUK Statut : %02X %02X",
            "< [RESP] PUK Status: %02X %02X",
            "< [RESP] PUK-Status: %02X %02X",
            "< [RESP] Stato PUK: %02X %02X",
            "< [RESP] Estado PUK: %02X %02X",
            "< [RESP] Status PUK: %02X %02X"
        },
        /* MSG_APDU_NO_CARD */
        {
            "[ERREUR PC/SC] Aucune carte connectee.",
            "[PC/SC ERROR] No card connected.",
            "[PC/SC-FEHLER] Keine Karte verbunden.",
            "[ERRORE PC/SC] Nessuna carta connessa.",
            "[ERROR PC/SC] Ninguna tarjeta conectada.",
            "[ERRO PC/SC] Nenhum cartao conectado."
        },
        /* MSG_APDU_XMIT_ERR */
        {
            "[ERREUR PC/SC] SCardTransmit code 0x%08lX",
            "[PC/SC ERROR] SCardTransmit code 0x%08lX",
            "[PC/SC-FEHLER] SCardTransmit Code 0x%08lX",
            "[ERRORE PC/SC] SCardTransmit codice 0x%08lX",
            "[ERROR PC/SC] SCardTransmit codigo 0x%08lX",
            "[ERRO PC/SC] SCardTransmit codigo 0x%08lX"
        },
        /* MSG_APDU_SHORT_ERR */
        {
            "[ERREUR APDU] Reponse trop courte (%lu octets).",
            "[APDU ERROR] Response too short (%lu bytes).",
            "[APDU-FEHLER] Antwort zu kurz (%lu Bytes).",
            "[ERRORE APDU] Risposta troppo corta (%lu byte).",
            "[ERROR APDU] Respuesta demasiado corta (%lu bytes).",
            "[ERRO APDU] Resposta muito curta (%lu bytes)."
        },
        /* MSG_GET_PUBKEY */
        {
            "> [GET PUBKEY slot=%02X] 00 84 06 %02X 00",
            "> [GET PUBKEY slot=%02X] 00 84 06 %02X 00",
            "> [GET PUBKEY slot=%02X] 00 84 06 %02X 00",
            "> [GET PUBKEY slot=%02X] 00 84 06 %02X 00",
            "> [GET PUBKEY slot=%02X] 00 84 06 %02X 00",
            "> [GET PUBKEY slot=%02X] 00 84 06 %02X 00"
        },
        /* MSG_PUBKEY_APDU_ERR */
        {
            "[ERREUR PUBKEY] Echec transport APDU.",
            "[PUBKEY ERROR] APDU transport failed.",
            "[PUBKEY-FEHLER] APDU-Transport fehlgeschlagen.",
            "[ERRORE PUBKEY] Trasporto APDU fallito.",
            "[ERROR PUBKEY] Fallo de transporte APDU.",
            "[ERRO PUBKEY] Falha no transporte APDU."
        },
        /* MSG_PUBKEY_SW_ERR */
        {
            "[ERREUR PUBKEY] Statut carte SW=%02X %02X sur slot %02X",
            "[PUBKEY ERROR] Card status SW=%02X %02X on slot %02X",
            "[PUBKEY-FEHLER] Kartenstatus SW=%02X %02X auf Slot %02X",
            "[ERRORE PUBKEY] Stato carta SW=%02X %02X sullo slot %02X",
            "[ERROR PUBKEY] Estado tarjeta SW=%02X %02X en slot %02X",
            "[ERRO PUBKEY] Status cartao SW=%02X %02X no slot %02X"
        },
        /* MSG_PUBKEY_FMT_ERR */
        {
            "[ERREUR PUBKEY] Format cle inattendu (%lu octets) : %s",
            "[PUBKEY ERROR] Unexpected key format (%lu bytes): %s",
            "[PUBKEY-FEHLER] Unerwartetes Schluesselformat (%lu Bytes): %s",
            "[ERRORE PUBKEY] Formato chiave inatteso (%lu byte): %s",
            "[ERROR PUBKEY] Formato de clave inesperado (%lu bytes): %s",
            "[ERRO PUBKEY] Formato de chave inesperado (%lu bytes): %s"
        },
        /* MSG_PUBKEY_OK */
        {
            "[SUCCESS slot=%02X] Cle publique lue (%lu octets) : %s",
            "[SUCCESS slot=%02X] Public key read (%lu bytes): %s",
            "[ERFOLG slot=%02X] Oeffentlicher Schluessel gelesen (%lu Bytes): %s",
            "[SUCCESSO slot=%02X] Chiave pubblica letta (%lu byte): %s",
            "[EXITO slot=%02X] Clave publica leida (%lu bytes): %s",
            "[SUCESSO slot=%02X] Chave publica lida (%lu bytes): %s"
        },
        /* MSG_KEY_DBG */
        {
            "[DBG KEY slot=%02X] Comp33=%s | HASH160=%s",
            "[DBG KEY slot=%02X] Comp33=%s | HASH160=%s",
            "[DBG KEY slot=%02X] Comp33=%s | HASH160=%s",
            "[DBG KEY slot=%02X] Comp33=%s | HASH160=%s",
            "[DBG KEY slot=%02X] Comp33=%s | HASH160=%s",
            "[DBG KEY slot=%02X] Comp33=%s | HASH160=%s"
        },
        /* MSG_ADDR_DERIVED */
        {
            "[AUTO ADDR slot=%02X] P2WPKH (%s) : %s",
            "[AUTO ADDR slot=%02X] P2WPKH (%s): %s",
            "[AUTO ADDR slot=%02X] P2WPKH (%s): %s",
            "[AUTO ADDR slot=%02X] P2WPKH (%s): %s",
            "[AUTO ADDR slot=%02X] P2WPKH (%s): %s",
            "[AUTO ADDR slot=%02X] P2WPKH (%s): %s"
        },
        /* MSG_UTXO_NO_ADDR */
        {
            "[INFO UTXO] Renseignez d'abord une adresse source.",
            "[UTXO INFO] Enter a source address first.",
            "[UTXO-INFO] Zuerst eine Quelladresse eingeben.",
            "[INFO UTXO] Inserisci prima un indirizzo sorgente.",
            "[INFO UTXO] Introduce primero una direccion de origen.",
            "[INFO UTXO] Informe primeiro um endereco de origem."
        },
        /* MSG_UTXO_HTTP_ERR */
        {
            "[ERREUR UTXO] Echec requete HTTPS vers %s.",
            "[UTXO ERROR] HTTPS request to %s failed.",
            "[UTXO-FEHLER] HTTPS-Anfrage an %s fehlgeschlagen.",
            "[ERRORE UTXO] Richiesta HTTPS verso %s fallita.",
            "[ERROR UTXO] Fallo de peticion HTTPS a %s.",
            "[ERRO UTXO] Falha na requisicao HTTPS para %s."
        },
        /* MSG_UTXO_RESP */
        {
            "[UTXO] Reponse (%lu octets) : %s",
            "[UTXO] Response (%lu bytes): %s",
            "[UTXO] Antwort (%lu Bytes): %s",
            "[UTXO] Risposta (%lu byte): %s",
            "[UTXO] Respuesta (%lu bytes): %s",
            "[UTXO] Resposta (%lu bytes): %s"
        },
        /* MSG_UTXO_NONE */
        {
            "[INFO UTXO] Aucun UTXO trouve pour %s.",
            "[UTXO INFO] No UTXO found for %s.",
            "[UTXO-INFO] Keine UTXOs fuer %s gefunden.",
            "[INFO UTXO] Nessun UTXO trovato per %s.",
            "[INFO UTXO] No se encontraron UTXO para %s.",
            "[INFO UTXO] Nenhum UTXO encontrado para %s."
        },
        /* MSG_UTXO_FOUND */
        {
            "[AUTO UTXO] %d UTXO(s) trouve(s) -> selection du plus eleve : %s:%d (%I64u sats)",
            "[AUTO UTXO] %d UTXO(s) found -> selecting highest: %s:%d (%I64u sats)",
            "[AUTO UTXO] %d UTXO(s) gefunden -> hoechster ausgewaehlt: %s:%d (%I64u sats)",
            "[AUTO UTXO] %d UTXO trovati -> selezionato il piu alto: %s:%d (%I64u sats)",
            "[AUTO UTXO] %d UTXO encontrados -> seleccionado el mayor: %s:%d (%I64u sats)",
            "[AUTO UTXO] %d UTXO(s) encontrado(s) -> selecionado o maior: %s:%d (%I64u sats)"
        },
        /* MSG_UTXO_AUTO_DEST */
        {
            "[AUTO IN/OUT] Destination = %s",
            "[AUTO IN/OUT] Destination = %s",
            "[AUTO IN/OUT] Ziel = %s",
            "[AUTO IN/OUT] Destinazione = %s",
            "[AUTO IN/OUT] Destino = %s",
            "[AUTO IN/OUT] Destino = %s"
        },
        /* MSG_UTXO_AUTO_AMT */
        {
            "[AUTO IN/OUT] Montant ajuste = %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Adjusted amount = %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Angepasster Betrag = %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Importo adeguato = %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Monto ajustado = %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Valor ajustado = %I64u sats (UTXO %I64u - Fee %I64u)"
        },
        /* MSG_UTXO_AUTO_SIGN */
        {
            "[AUTO IN/OUT slot=%02X] UTXO detecte -> lancement automatique de la signature APDU.",
            "[AUTO IN/OUT slot=%02X] UTXO detected -> launching automatic APDU signing.",
            "[AUTO IN/OUT slot=%02X] UTXO erkannt -> starte automatische APDU-Signatur.",
            "[AUTO IN/OUT slot=%02X] UTXO rilevato -> avvio automatico firma APDU.",
            "[AUTO IN/OUT slot=%02X] UTXO detectado -> iniciando firma APDU automatica.",
            "[AUTO IN/OUT slot=%02X] UTXO detectado -> iniciando assinatura APDU automatica."
        },
        /* MSG_TX_SUM_ERR */
        {
            "[ERREUR TX] Montant + frais (%I64u) > solde UTXO (%I64u).",
            "[TX ERROR] Amount + fee (%I64u) > UTXO balance (%I64u).",
            "[TX-FEHLER] Betrag + Gebuehr (%I64u) > UTXO-Guthaben (%I64u).",
            "[ERRORE TX] Importo + commissione (%I64u) > saldo UTXO (%I64u).",
            "[ERROR TX] Monto + comision (%I64u) > saldo UTXO (%I64u).",
            "[ERRO TX] Valor + taxa (%I64u) > saldo UTXO (%I64u)."
        },
        /* MSG_TX_PLAN */
        {
            "[TX PLAN slot=%02X] Input=%I64u sats | Send=%I64u sats | Fee=%I64u sats | Change=%I64u sats (%s)",
            "[TX PLAN slot=%02X] Input=%I64u sats | Send=%I64u sats | Fee=%I64u sats | Change=%I64u sats (%s)",
            "[TX PLAN slot=%02X] Input=%I64u sats | Send=%I64u sats | Fee=%I64u sats | Change=%I64u sats (%s)",
            "[TX PLAN slot=%02X] Input=%I64u sats | Send=%I64u sats | Fee=%I64u sats | Change=%I64u sats (%s)",
            "[TX PLAN slot=%02X] Input=%I64u sats | Send=%I64u sats | Fee=%I64u sats | Change=%I64u sats (%s)",
            "[TX PLAN slot=%02X] Input=%I64u sats | Send=%I64u sats | Fee=%I64u sats | Change=%I64u sats (%s)"
        },
        /* MSG_TX_CHANGE_ACTIVE */
        { "actif", "active", "aktiv", "attivo", "activo", "ativo" },
        /* MSG_TX_CHANGE_NONE */
        { "aucun", "none", "keiner", "nessuno", "ninguno", "nenhum" },
        /* MSG_SIGHASH_AUTO */
        {
            "[AUTO SIGHASH BIP143 slot=%02X] %s",
            "[AUTO SIGHASH BIP143 slot=%02X] %s",
            "[AUTO SIGHASH BIP143 slot=%02X] %s",
            "[AUTO SIGHASH BIP143 slot=%02X] %s",
            "[AUTO SIGHASH BIP143 slot=%02X] %s",
            "[AUTO SIGHASH BIP143 slot=%02X] %s"
        },
        /* MSG_SIGHASH_STOP */
        {
            "[STOP SIGNATURE] Impossible de construire le sighash depuis l'UTXO et aucun sighash manuel valide n'est present.",
            "[SIGN STOP] Cannot build sighash from UTXO and no valid manual sighash is entered.",
            "[SIGNATUR-STOPP] Sighash aus UTXO nicht erstellbar und kein gueltiger manueller Sighash vorhanden.",
            "[STOP FIRMA] Impossibile calcolare il sighash dall'UTXO e nessun sighash manuale valido presente.",
            "[STOP FIRMA] No se puede construir sighash desde UTXO y no hay sighash manual valido.",
            "[PARAR ASSINATURA] Nao foi possivel gerar sighash do UTXO e nao ha sighash manual valido."
        },
        /* MSG_SIGHASH_MANUAL */
        {
            "[INFO SIGNATURE] Utilisation du sighash manuel saisi dans l'UI.",
            "[SIGN INFO] Using manual sighash entered in UI.",
            "[SIGNATUR-INFO] Verwende manuell eingegebenen Sighash aus der UI.",
            "[INFO FIRMA] Uso del sighash manuale inserito nell'UI.",
            "[INFO FIRMA] Usando sighash manual introducido en la UI.",
            "[INFO ASSINATURA] Usando sighash manual inserido na UI."
        },
        /* MSG_SIGN_SEND_DIGEST */
        {
            "[SIGN slot=%02X] Envoi digest 32o (00 80 00 %02X 20)...",
            "[SIGN slot=%02X] Sending 32B digest (00 80 00 %02X 20)...",
            "[SIGN slot=%02X] Sende 32B-Digest (00 80 00 %02X 20)...",
            "[SIGN slot=%02X] Invio digest 32B (00 80 00 %02X 20)...",
            "[SIGN slot=%02X] Enviando digest 32B (00 80 00 %02X 20)...",
            "[SIGN slot=%02X] Enviando digest 32B (00 80 00 %02X 20)..."
        },
        /* MSG_SIGN_CHUNK */
        {
            "> [AUTO-CHUNK #%d slot=%02X] 00 86 00 %02X %02X",
            "> [AUTO-CHUNK #%d slot=%02X] 00 86 00 %02X %02X",
            "> [AUTO-CHUNK #%d slot=%02X] 00 86 00 %02X %02X",
            "> [AUTO-CHUNK #%d slot=%02X] 00 86 00 %02X %02X",
            "> [AUTO-CHUNK #%d slot=%02X] 00 86 00 %02X %02X",
            "> [AUTO-CHUNK #%d slot=%02X] 00 86 00 %02X %02X"
        },
        /* MSG_SIGN_FINAL_ERR */
        {
            "[ERREUR SIGNATURE slot=%02X] Statut final SW=%02X %02X, taille=%lu",
            "[SIGN ERROR slot=%02X] Final status SW=%02X %02X, size=%lu",
            "[SIGNATUR-FEHLER slot=%02X] Endstatus SW=%02X %02X, Groesse=%lu",
            "[ERRORE FIRMA slot=%02X] Stato finale SW=%02X %02X, dimensione=%lu",
            "[ERROR FIRMA slot=%02X] Estado final SW=%02X %02X, tamano=%lu",
            "[ERRO ASSINATURA slot=%02X] Status final SW=%02X %02X, tamanho=%lu"
        },
        /* MSG_SIG_BUF */
        {
            "[DBG SIG BUFFER slot=%02X] %lu octets : %s",
            "[DBG SIG BUFFER slot=%02X] %lu bytes: %s",
            "[DBG SIG BUFFER slot=%02X] %lu Bytes: %s",
            "[DBG SIG BUFFER slot=%02X] %lu byte: %s",
            "[DBG SIG BUFFER slot=%02X] %lu bytes: %s",
            "[DBG SIG BUFFER slot=%02X] %lu bytes: %s"
        },
        /* MSG_SIG_DER_OK */
        {
            "[DBG SIG OK slot=%02X] DER valide : tag=30 len=%02X (%lu octets)",
            "[DBG SIG OK slot=%02X] Valid DER: tag=30 len=%02X (%lu bytes)",
            "[DBG SIG OK slot=%02X] Gueltiges DER: tag=30 len=%02X (%lu Bytes)",
            "[DBG SIG OK slot=%02X] DER valido: tag=30 len=%02X (%lu byte)",
            "[DBG SIG OK slot=%02X] DER valido: tag=30 len=%02X (%lu bytes)",
            "[DBG SIG OK slot=%02X] DER valido: tag=30 len=%02X (%lu bytes)"
        },
        /* MSG_SIG_DER_WARN */
        {
            "[DBG SIG WARN slot=%02X] Structure DER non standard (%lu octets).",
            "[DBG SIG WARN slot=%02X] Non-standard DER structure (%lu bytes).",
            "[DBG SIG WARN slot=%02X] Nicht-standardmaessige DER-Struktur (%lu Bytes).",
            "[DBG SIG WARN slot=%02X] Struttura DER non standard (%lu byte).",
            "[DBG SIG WARN slot=%02X] Estructura DER no estandar (%lu bytes).",
            "[DBG SIG WARN slot=%02X] Estrutura DER fora do padrao (%lu bytes)."
        },
        /* MSG_SIG_EXTRACTED */
        {
            "[SIGNATURE EXTRAITE slot=%02X] %lu octets (sans SW 90 00)",
            "[EXTRACTED SIGNATURE slot=%02X] %lu bytes (without SW 90 00)",
            "[SIGNATUR EXTRAHIERT slot=%02X] %lu Bytes (ohne SW 90 00)",
            "[FIRMA ESTRATTA slot=%02X] %lu byte (senza SW 90 00)",
            "[FIRMA EXTRAIDA slot=%02X] %lu bytes (sin SW 90 00)",
            "[ASSINATURA EXTRAIDA slot=%02X] %lu bytes (sem SW 90 00)"
        },
        /* MSG_LOW_S_APPLIED */
        {
            "[LOW-S slot=%02X] S normalise (N - s) -> nouvelle DER (%lu octets)",
            "[LOW-S slot=%02X] S normalized (N - s) -> new DER (%lu bytes)",
            "[LOW-S slot=%02X] S normalisiert (N - s) -> neues DER (%lu Bytes)",
            "[LOW-S slot=%02X] S normalizzata (N - s) -> nuovo DER (%lu byte)",
            "[LOW-S slot=%02X] S normalizada (N - s) -> nuevo DER (%lu bytes)",
            "[LOW-S slot=%02X] S normalizado (N - s) -> novo DER (%lu bytes)"
        },
        /* MSG_SIG_DER_HEX */
        {
            "[SIG DER HEX slot=%02X] %s",
            "[SIG DER HEX slot=%02X] %s",
            "[SIG DER HEX slot=%02X] %s",
            "[SIG DER HEX slot=%02X] %s",
            "[SIG DER HEX slot=%02X] %s",
            "[SIG DER HEX slot=%02X] %s"
        },
        /* MSG_RAW_TX_HEX */
        {
            "[RAW SEGWIT TX HEX slot=%02X] %s",
            "[RAW SEGWIT TX HEX slot=%02X] %s",
            "[RAW SEGWIT TX HEX slot=%02X] %s",
            "[RAW SEGWIT TX HEX slot=%02X] %s",
            "[RAW SEGWIT TX HEX slot=%02X] %s",
            "[RAW SEGWIT TX HEX slot=%02X] %s"
        },
        /* MSG_INOUT_AUTO_DEST */
        {
            "[AUTO IN/OUT] Destination renseignee : %s",
            "[AUTO IN/OUT] Destination filled: %s",
            "[AUTO IN/OUT] Ziel eingetragen: %s",
            "[AUTO IN/OUT] Destinazione impostata: %s",
            "[AUTO IN/OUT] Destino completado: %s",
            "[AUTO IN/OUT] Destino preenchido: %s"
        },
        /* MSG_INOUT_AUTO_AMT */
        {
            "[AUTO IN/OUT] Montant recadre : %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Adjusted amount: %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Angepasster Betrag: %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Importo ricalcolato: %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Monto reajustado: %I64u sats (UTXO %I64u - Fee %I64u)",
            "[AUTO IN/OUT] Valor reajustado: %I64u sats (UTXO %I64u - Fee %I64u)"
        },
        /* MSG_BCAST_POST */
        {
            "> [HTTPS POST] %s%s",
            "> [HTTPS POST] %s%s",
            "> [HTTPS POST] %s%s",
            "> [HTTPS POST] %s%s",
            "> [HTTPS POST] %s%s",
            "> [HTTPS POST] %s%s"
        },
        /* MSG_BCAST_HTTP_ERR */
        {
            "[ERREUR BROADCAST] Echec envoi POST vers %s.",
            "[BROADCAST ERROR] POST request to %s failed.",
            "[BROADCAST-FEHLER] POST an %s fehlgeschlagen.",
            "[ERRORE BROADCAST] Invio POST a %s fallito.",
            "[ERROR BROADCAST] Fallo al enviar POST a %s.",
            "[ERRO BROADCAST] Falha ao enviar POST para %s."
        },
        /* MSG_BCAST_RESP */
        {
            "[BROADCAST REPONSE] %s",
            "[BROADCAST RESPONSE] %s",
            "[BROADCAST-ANTWORT] %s",
            "[RISPOSTA BROADCAST] %s",
            "[RESPUESTA BROADCAST] %s",
            "[RESPOSTA BROADCAST] %s"
        },
        /* MSG_CYCLE_DONE */
        {
            "[SUCCESS slot=%02X] Sequence APDU executee.",
            "[SUCCESS slot=%02X] APDU sequence completed.",
            "[ERFOLG slot=%02X] APDU-Sequenz ausgefuehrt.",
            "[SUCCESSO slot=%02X] Sequenza APDU eseguita.",
            "[EXITO slot=%02X] Secuencia APDU ejecutada.",
            "[SUCESSO slot=%02X] Sequencia APDU executada."
        }
    };

    int l = (int)g_app.lang;
    if (l < 0 || l >= LANG_COUNT) l = LANG_FR;
    return kMsgs[id][l];
}

enum UiLabelId {
    LBL_PROFILE = 0,
    LBL_SLOT,
    LBL_LANG,
    LBL_PIN,
    LBL_UNLOCK_PIN,
    LBL_PUK,
    LBL_UNLOCK_PUK,
    LBL_CONNECT,
    LBL_PUBKEY,
    LBL_GET_PUBKEY,
    LBL_NODE,
    LBL_AUTO_ALL,
    LBL_SRC_ADDR,
    LBL_FETCH_UTXO,
    LBL_UTXO_TXID,
    LBL_VOUT,
    LBL_SATS,
    LBL_DEST,
    LBL_AMOUNT,
    LBL_FEE,
    LBL_SIGHASH,
    LBL_BROADCAST,
    LBL_SIGN_SEND,
    LBL_PROF_BTC,
    LBL_PROF_TEST,
    LBL_COUNT
};

static const char* GetUiLabel(UiLabelId id) {
    static const char* kLabels[LBL_COUNT][LANG_COUNT] = {
        { "Profil :",              "Profile:",              "Profil:",              "Profilo:",              "Perfil:",              "Perfil:" },
        { "Slot:",                 "Slot:",                 "Slot:",                 "Slot:",                 "Slot:",                 "Slot:" },
        { "Langue:",               "Lang:",                 "Sprache:",              "Lingua:",               "Idioma:",               "Idioma:" },
        { "PIN:",                  "PIN:",                  "PIN:",                  "PIN:",                  "PIN:",                  "PIN:" },
        { "Unlock PIN",            "Unlock PIN",            "PIN entsperren",        "Sblocca PIN",           "Desbloq. PIN",          "Desbloq. PIN" },
        { "PUK:",                  "PUK:",                  "PUK:",                  "PUK:",                  "PUK:",                  "PUK:" },
        { "Unlock PUK",            "Unlock PUK",            "PUK entsperren",        "Sblocca PUK",           "Desbloq. PUK",          "Desbloq. PUK" },
        { "Connexion Carte",       "Connect Card",          "Karte verbinden",       "Connetti Carta",        "Conectar Tarjeta",      "Conectar Cartao" },
        { "PubKey Carte :",        "Card PubKey:",          "Karten-PubKey:",        "PubKey Carta:",         "PubKey Tarjeta:",       "PubKey Cartao:" },
        { "Lire PubKey",           "Read PubKey",           "PubKey lesen",          "Leggi PubKey",          "Leer PubKey",           "Ler PubKey" },
        { "Noeud (Test en 1er) :", "Node (Test first):",    "Knoten (Test zuerst):", "Nodo (Test prima):",    "Nodo (Test primero):",  "No (Teste primeiro):" },
        { "Auto Complet",          "Auto Complete",         "Auto Komplett",         "Auto Completo",         "Auto Completo",         "Auto Completo" },
        { "Adresse Source :",      "Source Address:",       "Quelladresse:",         "Indirizzo Sorgente:",   "Direccion Origen:",     "Endereco Origem:" },
        { "Fetch UTXO",            "Fetch UTXO",            "UTXO abrufen",          "Recupera UTXO",         "Obtener UTXO",          "Buscar UTXO" },
        { "UTXO TXID :",           "UTXO TXID:",            "UTXO TXID:",            "UTXO TXID:",            "UTXO TXID:",            "UTXO TXID:" },
        { "Vout :",                "Vout:",                 "Vout:",                 "Vout:",                 "Vout:",                 "Vout:" },
        { "Sats :",                "Sats:",                 "Sats:",                 "Sats:",                 "Sats:",                 "Sats:" },
        { "Destination :",         "Destination:",          "Ziel:",                 "Destinazione:",         "Destino:",              "Destino:" },
        { "Montant :",             "Amount:",               "Betrag:",               "Importo:",              "Monto:",                "Valor:" },
        { "Fee :",                 "Fee:",                  "Gebuehr:",              "Commissione:",          "Comision:",             "Taxa:" },
        { "Sighash (32o hex) :",   "Sighash (32B hex):",    "Sighash (32B hex):",    "Sighash (32B hex):",    "Sighash (32B hex):",    "Sighash (32B hex):" },
        { "Diffuser TX",           "Broadcast TX",          "TX senden",             "Invia TX",              "Difundir TX",           "Transmitir TX" },
        { "Signer (APDU)",         "Sign (APDU)",           "Signieren (APDU)",      "Firma (APDU)",          "Firmar (APDU)",         "Assinar (APDU)" },
        { "Bitcoin",               "Bitcoin",               "Bitcoin",               "Bitcoin",               "Bitcoin",               "Bitcoin" },
        { "Testnet",               "Testnet",               "Testnet",               "Testnet",               "Testnet",               "Testnet" }
    };

    int l = (int)g_app.lang;
    if (l < 0 || l >= LANG_COUNT) l = LANG_FR;
    return kLabels[id][l];
}

static void AppendLogLineRaw(const char* text) {
    HWND hLog = GetDlgItem(g_hWnd, IDC_EDT_LOG);
    if (!hLog) return;

    int len = GetWindowTextLengthA(hLog);
    SendMessageA(hLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageA(hLog, EM_REPLACESEL, FALSE, (LPARAM)text);
    SendMessageA(hLog, EM_REPLACESEL, FALSE, (LPARAM)"\r\n");
}

static void AppendLogMsg(MsgId id, ...) {
    char buf[1024];
    va_list args;
    va_start(args, id);
    _vsnprintf(buf, sizeof(buf) - 1, GetMsgTemplate(id), args);
    buf[sizeof(buf) - 1] = '\0';
    va_end(args);

    AppendLogLineRaw(buf);
}

static void ApplyLanguageToUI() {
    SetDlgItemTextA(g_hWnd, 201, GetUiLabel(LBL_PROFILE));
    SetDlgItemTextA(g_hWnd, 202, GetUiLabel(LBL_SLOT));
    SetDlgItemTextA(g_hWnd, 203, GetUiLabel(LBL_LANG));
    SetDlgItemTextA(g_hWnd, 204, GetUiLabel(LBL_PIN));
    SetDlgItemTextA(g_hWnd, IDC_BTN_UNLOCK_PIN, GetUiLabel(LBL_UNLOCK_PIN));
    SetDlgItemTextA(g_hWnd, 205, GetUiLabel(LBL_PUK));
    SetDlgItemTextA(g_hWnd, IDC_BTN_UNLOCK_PUK, GetUiLabel(LBL_UNLOCK_PUK));
    SetDlgItemTextA(g_hWnd, IDC_BTN_CONNECT, GetUiLabel(LBL_CONNECT));
    SetDlgItemTextA(g_hWnd, 206, GetUiLabel(LBL_PUBKEY));
    SetDlgItemTextA(g_hWnd, IDC_BTN_GETPUB, GetUiLabel(LBL_GET_PUBKEY));
    SetDlgItemTextA(g_hWnd, 207, GetUiLabel(LBL_NODE));
    SetDlgItemTextA(g_hWnd, IDC_BTN_AUTO_ALL, GetUiLabel(LBL_AUTO_ALL));
    SetDlgItemTextA(g_hWnd, 208, GetUiLabel(LBL_SRC_ADDR));
    SetDlgItemTextA(g_hWnd, IDC_BTN_FETCH_UTXO, GetUiLabel(LBL_FETCH_UTXO));
    SetDlgItemTextA(g_hWnd, 209, GetUiLabel(LBL_UTXO_TXID));
    SetDlgItemTextA(g_hWnd, 210, GetUiLabel(LBL_VOUT));
    SetDlgItemTextA(g_hWnd, 211, GetUiLabel(LBL_SATS));
    SetDlgItemTextA(g_hWnd, 212, GetUiLabel(LBL_DEST));
    SetDlgItemTextA(g_hWnd, 213, GetUiLabel(LBL_AMOUNT));
    SetDlgItemTextA(g_hWnd, 214, GetUiLabel(LBL_FEE));
    SetDlgItemTextA(g_hWnd, 215, GetUiLabel(LBL_SIGHASH));
    SetDlgItemTextA(g_hWnd, IDC_CHK_BROADCAST, GetUiLabel(LBL_BROADCAST));
    SetDlgItemTextA(g_hWnd, IDC_BTN_SIGN_SEND, GetUiLabel(LBL_SIGN_SEND));

    HWND hProf = GetDlgItem(g_hWnd, IDC_CMB_PROFILE);
    if (hProf) {
        int cur = (int)SendMessageA(hProf, CB_GETCURSEL, 0, 0);
        if (cur < 0) cur = 1;
        SendMessageA(hProf, CB_RESETCONTENT, 0, 0);
        SendMessageA(hProf, CB_ADDSTRING, 0, (LPARAM)GetUiLabel(LBL_PROF_BTC));
        SendMessageA(hProf, CB_ADDSTRING, 0, (LPARAM)GetUiLabel(LBL_PROF_TEST));
        SendMessageA(hProf, CB_SETCURSEL, cur, 0);
    }
}

static void SyncSelectedKeySlotFromUI() {
    HWND hSlot = GetDlgItem(g_hWnd, IDC_CMB_SLOT);
    if (hSlot) {
        int sel = (int)SendMessageA(hSlot, CB_GETCURSEL, 0, 0);
        if (sel >= 0 && sel <= 0x0F) {
            g_app.keySlot = (BYTE)sel;
        }
    }
}

static void SyncSelectedLanguageFromUI() {
    HWND hLang = GetDlgItem(g_hWnd, IDC_CMB_LANG);
    if (hLang) {
        int sel = (int)SendMessageA(hLang, CB_GETCURSEL, 0, 0);
        if (sel >= 0 && sel < LANG_COUNT) {
            g_app.lang = (AppLang)sel;
        }
    }
}

static void BytesToHex(const BYTE* data, DWORD len, char* outHex, size_t outSize, BOOL spaced) {
    size_t pos = 0;
    for (DWORD i = 0; i < len && pos + 4 < outSize; ++i) {
        int written = _snprintf(
            outHex + pos,
            outSize - pos,
            spaced ? (i + 1 < len ? "%02X " : "%02X") : "%02X",
            data[i]
        );
        if (written <= 0) break;
        pos += (size_t)written;
    }
    if (outSize > 0) {
        outHex[pos < outSize ? pos : outSize - 1] = '\0';
    }
}

static int HexCharToVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static DWORD HexToBytes(const char* hex, BYTE* outBuf, DWORD maxLen) {
    DWORD count = 0;
    int hi = -1;
    for (const char* p = hex; *p && count < maxLen; ++p) {
        int v = HexCharToVal(*p);
        if (v < 0) continue;
        if (hi < 0) {
            hi = v;
        } else {
            outBuf[count++] = (BYTE)((hi << 4) | v);
            hi = -1;
        }
    }
    return count;
}

static void ReverseBytes(BYTE* buf, size_t len) {
    for (size_t i = 0; i < len / 2; ++i) {
        BYTE tmp = buf[i];
        buf[i] = buf[len - 1 - i];
        buf[len - 1 - i] = tmp;
    }
}

static void WriteU32LE(BYTE* out, unsigned int v) {
    out[0] = (BYTE)(v & 0xFF);
    out[1] = (BYTE)((v >> 8) & 0xFF);
    out[2] = (BYTE)((v >> 16) & 0xFF);
    out[3] = (BYTE)((v >> 24) & 0xFF);
}

static void WriteU64LE(BYTE* out, unsigned __int64 v) {
    for (int i = 0; i < 8; ++i) {
        out[i] = (BYTE)((v >> (i * 8)) & 0xFF);
    }
}

static DWORD WriteCompactSize(BYTE* out, unsigned __int64 n) {
    if (n < 253) {
        out[0] = (BYTE)n;
        return 1;
    } else if (n <= 0xFFFF) {
        out[0] = 253;
        out[1] = (BYTE)(n & 0xFF);
        out[2] = (BYTE)((n >> 8) & 0xFF);
        return 3;
    } else if (n <= 0xFFFFFFFF) {
        out[0] = 254;
        WriteU32LE(out + 1, (unsigned int)n);
        return 5;
    } else {
        out[0] = 255;
        WriteU64LE(out + 1, n);
        return 9;
    }
}

static void GetSelectedNodeUrl(char* outUrl, size_t outSize) {
    outUrl[0] = '\0';
    HWND hCmb = GetDlgItem(g_hWnd, IDC_CMB_NODE);
    if (!hCmb) return;
    GetWindowTextA(hCmb, outUrl, (int)outSize);
}

static BOOL IsTestnetActive() {
    char nodeUrl[256] = { 0 };
    GetSelectedNodeUrl(nodeUrl, sizeof(nodeUrl));
    if (strstr(nodeUrl, "testnet") != NULL || strstr(nodeUrl, "signet") != NULL) {
        return TRUE;
    }
    HWND hProf = GetDlgItem(g_hWnd, IDC_CMB_PROFILE);
    if (hProf && SendMessageA(hProf, CB_GETCURSEL, 0, 0) == 1) {
        return TRUE;
    }
    return FALSE;
}

static unsigned int RotR32(unsigned int x, int n) {
    return (x >> n) | (x << (32 - n));
}

static void Sha256Transform(unsigned int state[8], const BYTE block[64]) {
    static const unsigned int k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };

    unsigned int w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = ((unsigned int)block[i * 4] << 24) |
               ((unsigned int)block[i * 4 + 1] << 16) |
               ((unsigned int)block[i * 4 + 2] << 8) |
               ((unsigned int)block[i * 4 + 3]);
    }
    for (int i = 16; i < 64; ++i) {
        unsigned int s0 = RotR32(w[i - 15], 7) ^ RotR32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        unsigned int s1 = RotR32(w[i - 2], 17) ^ RotR32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    unsigned int a = state[0], b = state[1], c = state[2], d = state[3];
    unsigned int e = state[4], f = state[5], g = state[6], h = state[7];

    for (int i = 0; i < 64; ++i) {
        unsigned int S1 = RotR32(e, 6) ^ RotR32(e, 11) ^ RotR32(e, 25);
        unsigned int ch = (e & f) ^ ((~e) & g);
        unsigned int temp1 = h + S1 + ch + k[i] + w[i];
        unsigned int S0 = RotR32(a, 2) ^ RotR32(a, 13) ^ RotR32(a, 22);
        unsigned int maj = (a & b) ^ (a & c) ^ (b & c);
        unsigned int temp2 = S0 + maj;

        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }

    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

static void Sha256(const BYTE* data, size_t len, BYTE out32[32]) {
    unsigned int state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    BYTE buf[64];
    size_t idx = 0;
    unsigned __int64 totalBits = (unsigned __int64)len * 8ULL;

    for (size_t i = 0; i < len; ++i) {
        buf[idx++] = data[i];
        if (idx == 64) {
            Sha256Transform(state, buf);
            idx = 0;
        }
    }

    buf[idx++] = 0x80;
    if (idx > 56) {
        while (idx < 64) buf[idx++] = 0;
        Sha256Transform(state, buf);
        idx = 0;
    }
    while (idx < 56) buf[idx++] = 0;

    for (int i = 7; i >= 0; --i) {
        buf[idx++] = (BYTE)((totalBits >> (i * 8)) & 0xFF);
    }
    Sha256Transform(state, buf);

    for (int i = 0; i < 8; ++i) {
        out32[i * 4]     = (BYTE)((state[i] >> 24) & 0xFF);
        out32[i * 4 + 1] = (BYTE)((state[i] >> 16) & 0xFF);
        out32[i * 4 + 2] = (BYTE)((state[i] >> 8) & 0xFF);
        out32[i * 4 + 3] = (BYTE)(state[i] & 0xFF);
    }
}

static void Sha256d(const BYTE* data, size_t len, BYTE out32[32]) {
    BYTE first[32];
    Sha256(data, len, first);
    Sha256(first, 32, out32);
}

static unsigned int RotL32(unsigned int x, int n) {
    return (x << n) | (x >> (32 - n));
}

static void Ripemd160Transform(unsigned int h[5], const BYTE block[64]) {
    static const int r[80] = {
        0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
        7,4,13,1,10,6,15,3,12,0,9,5,2,14,11,8,
        3,10,14,4,9,15,8,1,2,7,0,6,13,11,5,12,
        1,9,11,10,0,8,12,4,13,3,7,15,14,5,6,2,
        4,0,5,9,7,12,2,10,14,1,3,8,11,6,15,13
    };
    static const int rp[80] = {
        5,14,7,0,9,2,11,4,13,6,15,8,1,10,3,12,
        6,11,3,7,0,13,5,10,14,15,8,12,4,9,1,2,
        15,5,1,3,7,14,6,9,11,8,12,2,10,0,4,13,
        8,6,4,1,3,11,15,0,5,12,2,13,9,7,10,14,
        12,15,10,4,1,5,8,7,6,2,13,14,0,3,9,11
    };
    static const int s[80] = {
        11,14,15,12,5,8,7,9,11,13,14,15,6,7,9,8,
        7,6,8,13,11,9,7,15,7,12,15,9,11,7,13,12,
        11,13,6,7,14,9,13,15,14,8,13,6,5,12,7,5,
        11,12,14,15,14,15,9,8,9,14,5,6,8,6,5,12,
        9,15,5,11,6,8,13,12,5,12,13,14,11,8,5,6
    };
    static const int sp[80] = {
        8,9,9,11,13,15,15,5,7,7,8,11,14,14,12,6,
        9,13,15,7,12,8,9,11,7,7,12,7,6,15,13,11,
        9,7,15,11,8,6,6,14,12,13,5,14,13,13,7,5,
        15,5,8,11,14,14,6,14,6,9,12,9,12,5,15,8,
        8,5,12,9,12,5,14,6,8,13,6,5,15,13,11,11
    };

    unsigned int x[16];
    for (int i = 0; i < 16; ++i) {
        x[i] = ((unsigned int)block[i * 4]) |
               ((unsigned int)block[i * 4 + 1] << 8) |
               ((unsigned int)block[i * 4 + 2] << 16) |
               ((unsigned int)block[i * 4 + 3] << 24);
    }

    unsigned int al = h[0], bl = h[1], cl = h[2], dl = h[3], el = h[4];
    unsigned int ar = h[0], br = h[1], cr = h[2], dr = h[3], er = h[4];

    for (int j = 0; j < 80; ++j) {
        unsigned int f, kl;
        if (j < 16)      { f = bl ^ cl ^ dl; kl = 0x00000000; }
        else if (j < 32) { f = (bl & cl) | ((~bl) & dl); kl = 0x5a827999; }
        else if (j < 48) { f = (bl | (~cl)) ^ dl; kl = 0x6ed9eba1; }
        else if (j < 64) { f = (bl & dl) | (cl & (~dl)); kl = 0x8f1bbcdc; }
        else             { f = bl ^ (cl | (~dl)); kl = 0xa953fd4e; }

        unsigned int t = RotL32(al + f + x[r[j]] + kl, s[j]) + el;
        al = el; el = dl; dl = RotL32(cl, 10); cl = bl; bl = t;

        unsigned int fp, kr;
        if (j < 16)      { fp = br ^ (cr | (~dr)); kr = 0x50a28be6; }
        else if (j < 32) { fp = (br & dr) | (cr & (~dr)); kr = 0x5c4dd124; }
        else if (j < 48) { fp = (br | (~cr)) ^ dr; kr = 0x6d703ef3; }
        else if (j < 64) { fp = (br & cr) | ((~br) & dr); kr = 0x7a6d76e9; }
        else             { fp = br ^ cr ^ dr; kr = 0x00000000; }

        t = RotL32(ar + fp + x[rp[j]] + kr, sp[j]) + er;
        ar = er; er = dr; dr = RotL32(cr, 10); cr = br; br = t;
    }

    unsigned int t = h[1] + cl + dr;
    h[1] = h[2] + dl + er;
    h[2] = h[3] + el + ar;
    h[3] = h[4] + al + br;
    h[4] = h[0] + bl + cr;
    h[0] = t;
}

static void Ripemd160(const BYTE* data, size_t len, BYTE out20[20]) {
    unsigned int h[5] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 };
    BYTE buf[64];
    size_t idx = 0;
    unsigned __int64 totalBits = (unsigned __int64)len * 8ULL;

    for (size_t i = 0; i < len; ++i) {
        buf[idx++] = data[i];
        if (idx == 64) {
            Ripemd160Transform(h, buf);
            idx = 0;
        }
    }

    buf[idx++] = 0x80;
    if (idx > 56) {
        while (idx < 64) buf[idx++] = 0;
        Ripemd160Transform(h, buf);
        idx = 0;
    }
    while (idx < 56) buf[idx++] = 0;

    for (int i = 0; i < 8; ++i) {
        buf[idx++] = (BYTE)((totalBits >> (i * 8)) & 0xFF);
    }
    Ripemd160Transform(h, buf);

    for (int i = 0; i < 5; ++i) {
        out20[i * 4]     = (BYTE)(h[i] & 0xFF);
        out20[i * 4 + 1] = (BYTE)((h[i] >> 8) & 0xFF);
        out20[i * 4 + 2] = (BYTE)((h[i] >> 16) & 0xFF);
        out20[i * 4 + 3] = (BYTE)((h[i] >> 24) & 0xFF);
    }
}

static void Hash160(const BYTE* data, size_t len, BYTE out20[20]) {
    BYTE sha[32];
    Sha256(data, len, sha);
    Ripemd160(sha, 32, out20);
}

static int CompareBig256(const BYTE a[32], const BYTE b[32]) {
    for (int i = 0; i < 32; ++i) {
        if (a[i] < b[i]) return -1;
        if (a[i] > b[i]) return 1;
    }
    return 0;
}

static void SubBig256(const BYTE a[32], const BYTE b[32], BYTE out[32]) {
    int borrow = 0;
    for (int i = 31; i >= 0; --i) {
        int diff = (int)a[i] - (int)b[i] - borrow;
        if (diff < 0) {
            diff += 256;
            borrow = 1;
        } else {
            borrow = 0;
        }
        out[i] = (BYTE)diff;
    }
}

static void ScalarToMinimalDerInt(const BYTE val32[32], BYTE* outDerInt, DWORD* outLen) {
    int start = 0;
    while (start < 31 && val32[start] == 0) {
        start++;
    }
    DWORD bodyLen = (DWORD)(32 - start);
    BOOL needPad = (val32[start] & 0x80) != 0;

    outDerInt[0] = 0x02;
    outDerInt[1] = (BYTE)(bodyLen + (needPad ? 1 : 0));
    DWORD pos = 2;
    if (needPad) {
        outDerInt[pos++] = 0x00;
    }
    memcpy(outDerInt + pos, val32 + start, bodyLen);
    pos += bodyLen;
    *outLen = pos;
}

static BOOL NormalizeDerLowS(const BYTE* inDer, DWORD inDerLen, BYTE* outDer, DWORD* ioOutDerLen, BOOL* outModified) {
    if (outModified) *outModified = FALSE;
    if (!inDer || inDerLen < 8 || inDer[0] != 0x30 || (DWORD)inDer[1] + 2 != inDerLen) {
        return FALSE;
    }

    DWORD pos = 2;
    if (pos + 2 > inDerLen || inDer[pos] != 0x02) return FALSE;
    DWORD rLen = inDer[pos + 1];
    const BYTE* rRaw = inDer + pos + 2;
    pos += 2 + rLen;
    if (pos > inDerLen || rLen == 0 || rLen > 33) return FALSE;

    if (pos + 2 > inDerLen || inDer[pos] != 0x02) return FALSE;
    DWORD sLen = inDer[pos + 1];
    const BYTE* sRaw = inDer + pos + 2;
    pos += 2 + sLen;
    if (pos != inDerLen || sLen == 0 || sLen > 33) return FALSE;

    BYTE s32[32];
    memset(s32, 0, sizeof(s32));
    if (sLen > 32) {
        if (sRaw[0] != 0x00) return FALSE;
        memcpy(s32, sRaw + 1, 32);
    } else {
        memcpy(s32 + (32 - sLen), sRaw, sLen);
    }

    static const BYTE SECP256K1_N[32] = {
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFE,
        0xBA,0xAE,0xDC,0xE6,0xAF,0x48,0xA0,0x3B,
        0xBF,0xD2,0x5E,0x8C,0xD0,0x36,0x41,0x41
    };
    static const BYTE SECP256K1_HALF_N[32] = {
        0x7F,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0x5D,0x57,0x6E,0x73,0x57,0xA4,0x50,0x1D,
        0xDF,0xE9,0x2F,0x46,0x68,0x1B,0x20,0xA0
    };

    if (CompareBig256(s32, SECP256K1_HALF_N) <= 0) {
        if (inDerLen > *ioOutDerLen) return FALSE;
        memcpy(outDer, inDer, inDerLen);
        *ioOutDerLen = inDerLen;
        return TRUE;
    }

    BYTE sLow32[32];
    SubBig256(SECP256K1_N, s32, sLow32);

    BYTE r32[32];
    memset(r32, 0, sizeof(r32));
    if (rLen > 32) {
        if (rRaw[0] != 0x00) return FALSE;
        memcpy(r32, rRaw + 1, 32);
    } else {
        memcpy(r32 + (32 - rLen), rRaw, rLen);
    }

    BYTE rDer[36], sDer[36];
    DWORD rDerLen = 0, sDerLen = 0;
    ScalarToMinimalDerInt(r32, rDer, &rDerLen);
    ScalarToMinimalDerInt(sLow32, sDer, &sDerLen);

    DWORD totalLen = 2 + rDerLen + sDerLen;
    if (totalLen > *ioOutDerLen || rDerLen + sDerLen > 255) return FALSE;

    outDer[0] = 0x30;
    outDer[1] = (BYTE)(rDerLen + sDerLen);
    memcpy(outDer + 2, rDer, rDerLen);
    memcpy(outDer + 2 + rDerLen, sDer, sDerLen);
    *ioOutDerLen = totalLen;
    if (outModified) *outModified = TRUE;
    return TRUE;
}

static const char BECH32_CHARSET[] = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";

static int Bech32CharVal(char c) {
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    for (int i = 0; i < 32; ++i) {
        if (BECH32_CHARSET[i] == c) return i;
    }
    return -1;
}

static unsigned int Bech32Polymod(const BYTE* values, size_t len) {
    static const unsigned int gen[5] = { 0x3b6a57b2, 0x26508e6d, 0x1ea119fa, 0x3d4233dd, 0x2a1462b3 };
    unsigned int chk = 1;
    for (size_t i = 0; i < len; ++i) {
        unsigned int top = chk >> 25;
        chk = ((chk & 0x1ffffff) << 5) ^ values[i];
        for (int j = 0; j < 5; ++j) {
            if ((top >> j) & 1) chk ^= gen[j];
        }
    }
    return chk;
}

static size_t ConvertBits(const BYTE* in, size_t inLen, int fromBits, int toBits, BOOL pad, BYTE* out, size_t maxOut) {
    int acc = 0;
    int bits = 0;
    size_t pos = 0;
    int maxv = (1 << toBits) - 1;

    for (size_t i = 0; i < inLen; ++i) {
        acc = (acc << fromBits) | in[i];
        bits += fromBits;
        while (bits >= toBits) {
            bits -= toBits;
            if (pos < maxOut) out[pos++] = (BYTE)((acc >> bits) & maxv);
        }
    }
    if (pad) {
        if (bits > 0 && pos < maxOut) {
            out[pos++] = (BYTE)((acc << (toBits - bits)) & maxv);
        }
    } else if (bits >= fromBits || ((acc << (toBits - bits)) & maxv)) {
        return 0;
    }
    return pos;
}

static BOOL EncodeSegwitAddress(const char* hrp, BYTE witVer, const BYTE* witProg, size_t witProgLen, char* outAddr, size_t outSize) {
    BYTE data5[64];
    data5[0] = witVer;
    size_t convLen = ConvertBits(witProg, witProgLen, 8, 5, TRUE, data5 + 1, sizeof(data5) - 1);
    if (convLen == 0) return FALSE;
    size_t dataLen = 1 + convLen;

    size_t hrpLen = strlen(hrp);
    BYTE hrpExpand[32];
    if (hrpLen * 2 + 1 + dataLen + 6 > 128) return FALSE;

    size_t expPos = 0;
    for (size_t i = 0; i < hrpLen; ++i) hrpExpand[expPos++] = (BYTE)(hrp[i] >> 5);
    hrpExpand[expPos++] = 0;
    for (size_t i = 0; i < hrpLen; ++i) hrpExpand[expPos++] = (BYTE)(hrp[i] & 31);

    BYTE polymodInput[160];
    memcpy(polymodInput, hrpExpand, expPos);
    memcpy(polymodInput + expPos, data5, dataLen);
    memset(polymodInput + expPos + dataLen, 0, 6);

    unsigned int polymod = Bech32Polymod(polymodInput, expPos + dataLen + 6) ^ 1;
    BYTE checksum[6];
    for (int i = 0; i < 6; ++i) {
        checksum[i] = (BYTE)((polymod >> ((5 - i) * 5)) & 31);
    }

    size_t totalChars = hrpLen + 1 + dataLen + 6;
    if (totalChars + 1 > outSize) return FALSE;

    size_t p = 0;
    for (size_t i = 0; i < hrpLen; ++i) outAddr[p++] = hrp[i];
    outAddr[p++] = '1';
    for (size_t i = 0; i < dataLen; ++i) outAddr[p++] = BECH32_CHARSET[data5[i]];
    for (size_t i = 0; i < 6; ++i) outAddr[p++] = BECH32_CHARSET[checksum[i]];
    outAddr[p] = '\0';
    return TRUE;
}

static BOOL AddressToScriptPubKey(const char* addr, BYTE* outScript, DWORD* outScriptLen) {
    if (!addr || !addr[0]) return FALSE;

    const char* sep = strrchr(addr, '1');
    if (sep && sep > addr) {
        char hrp[16];
        size_t hrpLen = (size_t)(sep - addr);
        if (hrpLen >= sizeof(hrp)) return FALSE;
        for (size_t i = 0; i < hrpLen; ++i) {
            char c = addr[i];
            if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            hrp[i] = c;
        }
        hrp[hrpLen] = '\0';

        const char* dataPart = sep + 1;
        size_t dataPartLen = strlen(dataPart);
        if (dataPartLen < 7) return FALSE;

        BYTE vals[128];
        for (size_t i = 0; i < dataPartLen; ++i) {
            int v = Bech32CharVal(dataPart[i]);
            if (v < 0) return FALSE;
            vals[i] = (BYTE)v;
        }

        size_t payloadLen = dataPartLen - 6;
        BYTE hrpExpand[32];
        size_t expPos = 0;
        for (size_t i = 0; i < hrpLen; ++i) hrpExpand[expPos++] = (BYTE)(hrp[i] >> 5);
        hrpExpand[expPos++] = 0;
        for (size_t i = 0; i < hrpLen; ++i) hrpExpand[expPos++] = (BYTE)(hrp[i] & 31);

        BYTE chkBuf[160];
        memcpy(chkBuf, hrpExpand, expPos);
        memcpy(chkBuf + expPos, vals, dataPartLen);
        if (Bech32Polymod(chkBuf, expPos + dataPartLen) != 1) return FALSE;

        BYTE witVer = vals[0];
        BYTE prog8[40];
        size_t prog8Len = ConvertBits(vals + 1, payloadLen - 1, 5, 8, FALSE, prog8, sizeof(prog8));
        if (witVer == 0 && prog8Len == 20) {
            outScript[0] = 0x00;
            outScript[1] = 0x14;
            memcpy(outScript + 2, prog8, 20);
            *outScriptLen = 22;
            return TRUE;
        }
        return FALSE;
    }

    static const char* B58 = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";
    BYTE num[32];
    memset(num, 0, sizeof(num));
    size_t leadingZeros = 0;
    for (const char* p = addr; *p == '1'; ++p) leadingZeros++;

    for (const char* p = addr; *p; ++p) {
        const char* found = strchr(B58, *p);
        if (!found) return FALSE;
        unsigned int carry = (unsigned int)(found - B58);
        for (int i = 31; i >= 0; --i) {
            carry += 58U * (unsigned int)num[i];
            num[i] = (BYTE)(carry & 0xFF);
            carry >>= 8;
        }
    }

    BYTE raw[32];
    size_t rawLen = 0;
    size_t firstNonZero = 0;
    while (firstNonZero < 32 && num[firstNonZero] == 0) firstNonZero++;
    for (size_t i = 0; i < leadingZeros && rawLen < 32; ++i) raw[rawLen++] = 0;
    for (size_t i = firstNonZero; i < 32 && rawLen < 32; ++i) raw[rawLen++] = num[i];

    if (rawLen != 25) return FALSE;
    BYTE chk[32];
    Sha256d(raw, 21, chk);
    if (memcmp(chk, raw + 21, 4) != 0) return FALSE;

    outScript[0] = 0x76;
    outScript[1] = 0xA9;
    outScript[2] = 0x14;
    memcpy(outScript + 3, raw + 1, 20);
    outScript[23] = 0x88;
    outScript[24] = 0xAC;
    *outScriptLen = 25;
    return TRUE;
}

static void DisconnectCardInternal() {
    if (g_app.bConnected && g_app.hCard) {
        SCardDisconnect(g_app.hCard, SCARD_LEAVE_CARD);
    }
    g_app.hCard = 0;
    g_app.dwActiveProtocol = 0;
    g_app.bConnected = FALSE;
    g_app.bPinVerified = FALSE;

    if (g_app.hContext) {
        SCardReleaseContext(g_app.hContext);
        g_app.hContext = 0;
    }
}

static BOOL TransmitRawAPDU(const BYTE* sendApdu, DWORD sendLen, BYTE* recvBuf, DWORD* ioRecvLen) {
    if (!g_app.bConnected || !g_app.hCard) {
        AppendLogMsg(MSG_APDU_NO_CARD);
        return FALSE;
    }

    const SCARD_IO_REQUEST* pioSend = (g_app.dwActiveProtocol == SCARD_PROTOCOL_T1)
        ? SCARD_PCI_T1
        : SCARD_PCI_T0;

    SCARD_IO_REQUEST pioRecv;
    ZeroMemory(&pioRecv, sizeof(pioRecv));
    pioRecv.dwProtocol = g_app.dwActiveProtocol;
    pioRecv.cbPciLength = sizeof(pioRecv);

    char hexSend[512];
    BytesToHex(sendApdu, sendLen, hexSend, sizeof(hexSend), TRUE);
    char lineSend[560];
    _snprintf(lineSend, sizeof(lineSend) - 1, "> [SEND] %s", hexSend);
    lineSend[sizeof(lineSend) - 1] = '\0';
    AppendLogLineRaw(lineSend);

    LONG rc = SCardTransmit(g_app.hCard, pioSend, sendApdu, sendLen, &pioRecv, recvBuf, ioRecvLen);
    if (rc != SCARD_S_SUCCESS) {
        AppendLogMsg(MSG_APDU_XMIT_ERR, (unsigned long)rc);
        return FALSE;
    }

    char hexRecv[1024];
    BytesToHex(recvBuf, *ioRecvLen, hexRecv, sizeof(hexRecv), TRUE);
    char lineRecv[1080];
    _snprintf(lineRecv, sizeof(lineRecv) - 1, "< [RESP] %s", hexRecv);
    lineRecv[sizeof(lineRecv) - 1] = '\0';
    AppendLogLineRaw(lineRecv);
    return TRUE;
}

static BOOL TransmitAPDUWithGetResponse(const BYTE* sendApdu, DWORD sendLen, BYTE* outData, DWORD* ioDataLen, BYTE* outSw1, BYTE* outSw2) {
    BYTE temp[512];
    DWORD tempLen = sizeof(temp);

    if (!TransmitRawAPDU(sendApdu, sendLen, temp, &tempLen)) {
        return FALSE;
    }
    if (tempLen < 2) {
        AppendLogMsg(MSG_APDU_SHORT_ERR, (unsigned long)tempLen);
        return FALSE;
    }

    BYTE sw1 = temp[tempLen - 2];
    BYTE sw2 = temp[tempLen - 1];
    DWORD bodyLen = tempLen - 2;

    if (bodyLen > 0 && outData && ioDataLen) {
        DWORD copyLen = (bodyLen < *ioDataLen) ? bodyLen : *ioDataLen;
        memcpy(outData, temp, copyLen);
        *ioDataLen = copyLen;
    } else if (ioDataLen) {
        *ioDataLen = 0;
    }

    while (sw1 == 0x61 && sw2 > 0) {
        BYTE getResp[5] = { 0x00, 0xC0, 0x00, 0x00, sw2 };
        BYTE chunk[512];
        DWORD chunkLen = sizeof(chunk);

        char lineGr[128];
        _snprintf(lineGr, sizeof(lineGr) - 1, "> [AUTO GET RESPONSE] 00 C0 00 00 %02X", sw2);
        lineGr[sizeof(lineGr) - 1] = '\0';
        AppendLogLineRaw(lineGr);

        if (!TransmitRawAPDU(getResp, 5, chunk, &chunkLen) || chunkLen < 2) {
            return FALSE;
        }

        sw1 = chunk[chunkLen - 2];
        sw2 = chunk[chunkLen - 1];
        DWORD cBodyLen = chunkLen - 2;

        if (cBodyLen > 0 && outData && ioDataLen) {
            if (*ioDataLen + cBodyLen <= 512) {
                memcpy(outData + *ioDataLen, chunk, cBodyLen);
                *ioDataLen += cBodyLen;
            }
        }
    }

    if (outSw1) *outSw1 = sw1;
    if (outSw2) *outSw2 = sw2;
    return TRUE;
}

static BOOL VerifyPinFromUI() {
    if (!g_app.bConnected || !g_app.hCard) {
        AppendLogMsg(MSG_PIN_NO_CARD);
        g_app.bPinVerified = FALSE;
        return FALSE;
    }

    char pinBuf[32] = { 0 };
    GetDlgItemTextA(g_hWnd, IDC_EDT_PIN, pinBuf, sizeof(pinBuf));
    DWORD pinLen = (DWORD)strlen(pinBuf);
    if (pinLen < 4 || pinLen > 16) {
        AppendLogMsg(MSG_PIN_LEN_ERR);
        g_app.bPinVerified = FALSE;
        return FALSE;
    }

    BYTE verifyApdu[22];
    verifyApdu[0] = 0x00;
    verifyApdu[1] = 0x20;
    verifyApdu[2] = 0x00;
    verifyApdu[3] = 0x00;
    verifyApdu[4] = (BYTE)pinLen;
    memcpy(verifyApdu + 5, pinBuf, pinLen);

    BYTE dummy[64];
    DWORD dummyLen = sizeof(dummy);
    BYTE sw1 = 0, sw2 = 0;
    if (!TransmitAPDUWithGetResponse(verifyApdu, 5 + pinLen, dummy, &dummyLen, &sw1, &sw2)) {
        g_app.bPinVerified = FALSE;
        return FALSE;
    }

    AppendLogMsg(MSG_PIN_STATUS, sw1, sw2);
    if (sw1 == 0x90 && sw2 == 0x00) {
        g_app.bPinVerified = TRUE;
        return TRUE;
    }

    g_app.bPinVerified = FALSE;
    AppendLogMsg(MSG_PIN_FAIL, sw1, sw2);
    return FALSE;
}

static BOOL UnlockWithPukFromUI() {
    if (!g_app.bConnected || !g_app.hCard) {
        AppendLogMsg(MSG_PUK_NO_CARD);
        return FALSE;
    }

    char pukBuf[32] = { 0 };
    GetDlgItemTextA(g_hWnd, IDC_EDT_PUK, pukBuf, sizeof(pukBuf));
    DWORD pukLen = (DWORD)strlen(pukBuf);
    if (pukLen != 8) {
        AppendLogMsg(MSG_PUK_LEN_ERR);
        return FALSE;
    }

    BYTE pukApdu[13] = { 0x00, 0x28, 0x00, 0x00, 0x08 };
    memcpy(pukApdu + 5, pukBuf, 8);

    BYTE dummy[64];
    DWORD dummyLen = sizeof(dummy);
    BYTE sw1 = 0, sw2 = 0;
    if (!TransmitAPDUWithGetResponse(pukApdu, 13, dummy, &dummyLen, &sw1, &sw2)) {
        return FALSE;
    }

    AppendLogMsg(MSG_PUK_STATUS, sw1, sw2);
    return (sw1 == 0x90 && sw2 == 0x00);
}

static BOOL ConnectCardOnly() {
    DisconnectCardInternal();

    LONG rc = SCardEstablishContext(SCARD_SCOPE_USER, NULL, NULL, &g_app.hContext);
    if (rc != SCARD_S_SUCCESS) {
        AppendLogMsg(MSG_PCSC_CTX_ERR, (unsigned long)rc);
        return FALSE;
    }

    DWORD cchReaders = SCARD_AUTOALLOCATE;
    LPSTR mszReaders = NULL;
    rc = SCardListReadersA(g_app.hContext, NULL, (LPSTR)&mszReaders, &cchReaders);
    if (rc != SCARD_S_SUCCESS || !mszReaders || !mszReaders[0]) {
        AppendLogMsg(MSG_PCSC_NO_READER);
        SCardReleaseContext(g_app.hContext);
        g_app.hContext = 0;
        return FALSE;
    }

    AppendLogMsg(MSG_PCSC_CONNECTING, mszReaders);

    DWORD dwProto = 0;
    rc = SCardConnectA(g_app.hContext, mszReaders, SCARD_SHARE_SHARED, SCARD_PROTOCOL_T0 | SCARD_PROTOCOL_T1, &g_app.hCard, &dwProto);
    SCardFreeMemory(g_app.hContext, mszReaders);

    if (rc != SCARD_S_SUCCESS) {
        AppendLogMsg(MSG_PCSC_CONN_ERR, (unsigned long)rc);
        SCardReleaseContext(g_app.hContext);
        g_app.hContext = 0;
        return FALSE;
    }

    g_app.dwActiveProtocol = dwProto;
    g_app.bConnected = TRUE;
    AppendLogMsg(MSG_CARD_CONNECTED, (unsigned long)(dwProto == SCARD_PROTOCOL_T1 ? 1 : 0));

    char szReaderName[256] = { 0 };
    DWORD cchLen = sizeof(szReaderName);
    DWORD dwState = 0;
    BYTE pbAtr[64] = { 0 };
    DWORD cbAtrLen = sizeof(pbAtr);
    if (SCardStatusA(g_app.hCard, szReaderName, &cchLen, &dwState, &dwProto, pbAtr, &cbAtrLen) == SCARD_S_SUCCESS && cbAtrLen > 0) {
        char atrHex[256];
        BytesToHex(pbAtr, cbAtrLen, atrHex, sizeof(atrHex), TRUE);
        char lineAtr[300];
        _snprintf(lineAtr, sizeof(lineAtr) - 1, "< [ATR] %s", atrHex);
        lineAtr[sizeof(lineAtr) - 1] = '\0';
        AppendLogLineRaw(lineAtr);
    }

    return TRUE;
}

static BOOL NormalizePublicKey(const BYTE* raw, DWORD rawLen, BYTE* outKey, DWORD* outKeyLen) {
    if (!raw || rawLen == 0) return FALSE;

    const BYTE* p = raw;
    DWORD len = rawLen;

    if (len >= 3 && p[0] == 0x00 && (DWORD)p[1] + 2 <= len) {
        DWORD innerLen = p[1];
        if (p[2] == 0x04 || p[2] == 0x02 || p[2] == 0x03 || p[2] == 0x30) {
            p += 2;
            len = innerLen;
        }
    }

    if (len > 65 && p[0] == 0x30) {
        for (DWORD i = 0; i + 66 <= len; ++i) {
            if (p[i] == 0x04 && (p[i + 1] == 0x41 || p[i + 1] == 0x21) && i + 2 + p[i + 1] <= len) {
                p = p + i + 2;
                len = p[i + 1];
                break;
            }
        }
    }

    if (len == 0 || len > 65) return FALSE;
    memcpy(outKey, p, len);
    *outKeyLen = len;
    return TRUE;
}

static BOOL ValidateDerSignature(const BYTE* sig, DWORD sigLen) {
    if (!sig || sigLen < 8) return FALSE;
    if (sig[0] != 0x30) return FALSE;
    if ((DWORD)sig[1] + 2 != sigLen) return FALSE;

    DWORD pos = 2;
    if (pos + 2 > sigLen || sig[pos] != 0x02) return FALSE;
    DWORD rLen = sig[pos + 1];
    pos += 2 + rLen;

    if (pos + 2 > sigLen || sig[pos] != 0x02) return FALSE;
    DWORD sLen = sig[pos + 1];
    pos += 2 + sLen;

    return (pos == sigLen && rLen > 0 && sLen > 0);
}

static void UpdateDerivedAddressFromPubkey() {
    g_app.hasPubkeyComp = FALSE;
    g_app.hasHash160 = FALSE;
    g_app.address[0] = '\0';

    if (g_app.pubkeyUncompLen == 65 && g_app.pubkeyUncomp[0] == 0x04) {
        g_app.pubkeyComp[0] = (g_app.pubkeyUncomp[64] & 1) ? 0x03 : 0x02;
        memcpy(g_app.pubkeyComp + 1, g_app.pubkeyUncomp + 1, 32);
        g_app.hasPubkeyComp = TRUE;
    } else if (g_app.pubkeyUncompLen == 33 && (g_app.pubkeyUncomp[0] == 0x02 || g_app.pubkeyUncomp[0] == 0x03)) {
        memcpy(g_app.pubkeyComp, g_app.pubkeyUncomp, 33);
        g_app.hasPubkeyComp = TRUE;
    }

    if (!g_app.hasPubkeyComp) return;

    Hash160(g_app.pubkeyComp, 33, g_app.pubKeyHash160);
    g_app.hasHash160 = TRUE;

    char compHex[80];
    char h160Hex[64];
    BytesToHex(g_app.pubkeyComp, 33, compHex, sizeof(compHex), FALSE);
    BytesToHex(g_app.pubKeyHash160, 20, h160Hex, sizeof(h160Hex), FALSE);
    AppendLogMsg(MSG_KEY_DBG, g_app.keySlot, compHex, h160Hex);

    BOOL bTestnet = IsTestnetActive();
    const char* hrp = bTestnet ? "tb" : "bc";

    HWND hProf = GetDlgItem(g_hWnd, IDC_CMB_PROFILE);
    if (hProf) {
        SendMessageA(hProf, CB_SETCURSEL, bTestnet ? 1 : 0, 0);
    }

    if (EncodeSegwitAddress(hrp, 0, g_app.pubKeyHash160, 20, g_app.address, sizeof(g_app.address))) {
        SetDlgItemTextA(g_hWnd, IDC_EDT_ADDRESS, g_app.address);
        AppendLogMsg(MSG_ADDR_DERIVED, g_app.keySlot, hrp, g_app.address);
    }
}

static BOOL HttpRequestText(const char* method, const char* host, const char* path, const char* postBody, char* outBuf, DWORD outSize) {
    HINTERNET hInternet = InternetOpenA("VexriumFaucet/2.3", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!hInternet) return FALSE;

    HINTERNET hConnect = InternetConnectA(hInternet, host, INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
    if (!hConnect) {
        InternetCloseHandle(hInternet);
        return FALSE;
    }

    DWORD reqFlags = INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE;
    HINTERNET hRequest = HttpOpenRequestA(hConnect, method, path, NULL, NULL, NULL, reqFlags, 0);
    if (!hRequest) {
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);
        return FALSE;
    }

    const char* headers = (strcmp(method, "POST") == 0) ? "Content-Type: text/plain\r\n" : NULL;
    DWORD headersLen = headers ? (DWORD)strlen(headers) : 0;
    LPVOID pBody = postBody ? (LPVOID)postBody : NULL;
    DWORD bodyLen = postBody ? (DWORD)strlen(postBody) : 0;

    BOOL ok = HttpSendRequestA(hRequest, headers, headersLen, pBody, bodyLen);
    DWORD totalRead = 0;
    if (ok) {
        while (totalRead + 1 < outSize) {
            DWORD readNow = 0;
            if (!InternetReadFile(hRequest, outBuf + totalRead, outSize - 1 - totalRead, &readNow) || readNow == 0) {
                break;
            }
            totalRead += readNow;
        }
    }
    outBuf[totalRead] = '\0';

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hInternet);
    return ok;
}

static BOOL FetchUtxoForAddress() {
    g_app.hasUtxo = FALSE;

    char addr[128] = { 0 };
    GetDlgItemTextA(g_hWnd, IDC_EDT_ADDRESS, addr, sizeof(addr));
    if (!addr[0]) {
        AppendLogMsg(MSG_UTXO_NO_ADDR);
        return FALSE;
    }

    char nodeUrl[256] = { 0 };
    GetSelectedNodeUrl(nodeUrl, sizeof(nodeUrl));

    char host[128] = "mempool.space";
    char basePath[128] = "";

    if (strstr(nodeUrl, "blockstream.info") != NULL) {
        strcpy(host, "blockstream.info");
    } else if (strstr(nodeUrl, "mempool.space") != NULL) {
        strcpy(host, "mempool.space");
    }

    if (strstr(nodeUrl, "/testnet4") != NULL || strstr(nodeUrl, "testnet4") != NULL) {
        strcpy(basePath, "/testnet4");
    } else if (strstr(nodeUrl, "/testnet") != NULL || strstr(nodeUrl, "testnet") != NULL) {
        strcpy(basePath, "/testnet");
    }

    char path[256];
    _snprintf(path, sizeof(path) - 1, "%s/api/address/%s/utxo", basePath, addr);
    path[sizeof(path) - 1] = '\0';

    char lineGet[400];
    _snprintf(lineGet, sizeof(lineGet) - 1, "> [HTTPS GET] %s%s", host, path);
    lineGet[sizeof(lineGet) - 1] = '\0';
    AppendLogLineRaw(lineGet);

    char resp[8192];
    if (!HttpRequestText("GET", host, path, NULL, resp, sizeof(resp))) {
        AppendLogMsg(MSG_UTXO_HTTP_ERR, host);
        return FALSE;
    }

    AppendLogMsg(MSG_UTXO_RESP, (unsigned long)strlen(resp), resp);

    char bestTxid[80] = { 0 };
    int bestVout = 0;
    unsigned __int64 bestSats = 0;
    int utxoCount = 0;

    const char* cursor = resp;
    while (1) {
        const char* pTxid = strstr(cursor, "\"txid\"");
        if (!pTxid) break;

        const char* objStart = pTxid;
        while (objStart > resp && *objStart != '{') --objStart;

        const char* q1 = strchr(pTxid + 6, '"');
        const char* q2 = q1 ? strchr(q1 + 1, '"') : NULL;
        if (!q1 || !q2 || q2 <= q1 + 1) break;

        int depth = 0;
        const char* pScan = objStart;
        const char* objEnd = resp + strlen(resp);
        while (*pScan) {
            if (*pScan == '{') depth++;
            else if (*pScan == '}') {
                depth--;
                if (depth == 0) {
                    objEnd = pScan + 1;
                    break;
                }
            }
            ++pScan;
        }

        char curTxid[80] = { 0 };
        size_t n = (size_t)(q2 - q1 - 1);
        if (n >= sizeof(curTxid)) n = sizeof(curTxid) - 1;
        memcpy(curTxid, q1 + 1, n);
        curTxid[n] = '\0';

        int curVout = 0;
        const char* pVout = strstr(objStart, "\"vout\"");
        if (pVout && pVout < objEnd) {
            const char* colon = strchr(pVout + 6, ':');
            if (colon && colon < objEnd) curVout = atoi(colon + 1);
        }

        unsigned __int64 curSats = 0;
        const char* pVal = strstr(objStart, "\"value\"");
        if (pVal && pVal < objEnd) {
            const char* colon = strchr(pVal + 7, ':');
            if (colon && colon < objEnd) curSats = _strtoui64(colon + 1, NULL, 10);
        }

        utxoCount++;
        if (utxoCount == 1 || curSats > bestSats) {
            strcpy(bestTxid, curTxid);
            bestVout = curVout;
            bestSats = curSats;
        }

        cursor = objEnd;
    }

    if (utxoCount == 0) {
        AppendLogMsg(MSG_UTXO_NONE, addr);
        return FALSE;
    }

    SetDlgItemTextA(g_hWnd, IDC_EDT_UTXO_TXID, bestTxid);

    char vBuf[16];
    _snprintf(vBuf, sizeof(vBuf) - 1, "%d", bestVout);
    vBuf[sizeof(vBuf) - 1] = '\0';
    SetDlgItemTextA(g_hWnd, IDC_EDT_UTXO_VOUT, vBuf);

    char sBuf[32];
    _snprintf(sBuf, sizeof(sBuf) - 1, "%I64u", bestSats);
    sBuf[sizeof(sBuf) - 1] = '\0';
    SetDlgItemTextA(g_hWnd, IDC_EDT_UTXO_SATS, sBuf);

    g_app.hasUtxo = (bestSats > 0);
    AppendLogMsg(MSG_UTXO_FOUND, utxoCount, bestTxid, bestVout, bestSats);

    if (g_app.hasUtxo && g_app.address[0]) {
        char curDest[128] = { 0 };
        char curFee[32] = { 0 };
        GetDlgItemTextA(g_hWnd, IDC_EDT_DEST, curDest, sizeof(curDest));
        GetDlgItemTextA(g_hWnd, IDC_EDT_FEE, curFee, sizeof(curFee));

        unsigned __int64 feeSats = _strtoui64(curFee, NULL, 10);
        if (feeSats == 0) {
            feeSats = 500;
            SetDlgItemTextA(g_hWnd, IDC_EDT_FEE, "500");
        }

        if (curDest[0] == '\0') {
            SetDlgItemTextA(g_hWnd, IDC_EDT_DEST, g_app.address);
            AppendLogMsg(MSG_UTXO_AUTO_DEST, g_app.address);
        }

        if (bestSats > feeSats) {
            unsigned __int64 autoSend = bestSats - feeSats;
            char amtBuf[32];
            _snprintf(amtBuf, sizeof(amtBuf) - 1, "%I64u", autoSend);
            amtBuf[sizeof(amtBuf) - 1] = '\0';
            SetDlgItemTextA(g_hWnd, IDC_EDT_AMOUNT, amtBuf);
            AppendLogMsg(MSG_UTXO_AUTO_AMT, autoSend, bestSats, feeSats);
        }
    }

    return TRUE;
}

static BOOL ReadPublicKeyFromCard(BOOL autoSignOnUtxo) {
    SyncSelectedKeySlotFromUI();

    if (!g_app.bConnected && !ConnectCardOnly()) {
        return FALSE;
    }

    if (!g_app.bPinVerified && !VerifyPinFromUI()) {
        AppendLogMsg(MSG_PIN_STOP_PUBKEY);
        return FALSE;
    }

    BYTE slot = g_app.keySlot;
    BYTE getPubApdu[5] = { 0x00, 0x84, 0x06, slot, 0x00 };
    BYTE dataBuf[512];
    DWORD dataLen = sizeof(dataBuf);
    BYTE sw1 = 0, sw2 = 0;

    AppendLogMsg(MSG_GET_PUBKEY, slot, slot);
    if (!TransmitAPDUWithGetResponse(getPubApdu, 5, dataBuf, &dataLen, &sw1, &sw2)) {
        AppendLogMsg(MSG_PUBKEY_APDU_ERR);
        return FALSE;
    }

    if (sw1 != 0x90 || sw2 != 0x00) {
        AppendLogMsg(MSG_PUBKEY_SW_ERR, sw1, sw2, slot);
        return FALSE;
    }

    BYTE cleanKey[65];
    DWORD cleanLen = 0;
    if (!NormalizePublicKey(dataBuf, dataLen, cleanKey, &cleanLen)) {
        char rawHex[512];
        BytesToHex(dataBuf, dataLen, rawHex, sizeof(rawHex), TRUE);
        AppendLogMsg(MSG_PUBKEY_FMT_ERR, (unsigned long)dataLen, rawHex);
        return FALSE;
    }

    memcpy(g_app.pubkeyUncomp, cleanKey, cleanLen);
    g_app.pubkeyUncompLen = cleanLen;

    char pubHex[200];
    BytesToHex(g_app.pubkeyUncomp, g_app.pubkeyUncompLen, pubHex, sizeof(pubHex), FALSE);
    SetDlgItemTextA(g_hWnd, IDC_EDT_PUBKEY, pubHex);
    AppendLogMsg(MSG_PUBKEY_OK, slot, (unsigned long)g_app.pubkeyUncompLen, pubHex);

    UpdateDerivedAddressFromPubkey();
    if (g_app.address[0]) {
        FetchUtxoForAddress();
        if (autoSignOnUtxo && g_app.hasUtxo) {
            AppendLogMsg(MSG_UTXO_AUTO_SIGN, slot);
            ExecuteSignAndSendFromUI();
        }
    }
    return TRUE;
}

static BOOL BuildSegwitSighashAndTx(
    const BYTE* txidBe32,
    unsigned int vout,
    unsigned __int64 utxoSats,
    const BYTE* destScript,
    DWORD destScriptLen,
    unsigned __int64 sendSats,
    unsigned __int64 feeSats,
    BYTE outSighash32[32],
    BYTE* outUnsignedSegwitTx,
    DWORD* ioUnsignedSegwitTxLen
) {
    if (!g_app.hasPubkeyComp || !g_app.hasHash160) return FALSE;
    if (sendSats + feeSats > utxoSats) {
        AppendLogMsg(MSG_TX_SUM_ERR, sendSats + feeSats, utxoSats);
        return FALSE;
    }

    unsigned __int64 changeSats = utxoSats - sendSats - feeSats;
    BOOL hasChange = (changeSats >= 546);

    AppendLogMsg(
        MSG_TX_PLAN,
        g_app.keySlot,
        utxoSats,
        sendSats,
        feeSats,
        changeSats,
        GetMsgTemplate(hasChange ? MSG_TX_CHANGE_ACTIVE : MSG_TX_CHANGE_NONE)
    );

    BYTE prevoutLE[36];
    memcpy(prevoutLE, txidBe32, 32);
    ReverseBytes(prevoutLE, 32);
    WriteU32LE(prevoutLE + 32, vout);

    BYTE seqLE[4];
    WriteU32LE(seqLE, 0xFFFFFFFD);

    BYTE hashPrevouts[32];
    Sha256d(prevoutLE, 36, hashPrevouts);

    BYTE hashSequence[32];
    Sha256d(seqLE, 4, hashSequence);

    BYTE outputsBuf[256];
    DWORD outputsPos = 0;
    DWORD outCount = 0;

    WriteU64LE(outputsBuf + outputsPos, sendSats);
    outputsPos += 8;
    outputsPos += WriteCompactSize(outputsBuf + outputsPos, destScriptLen);
    memcpy(outputsBuf + outputsPos, destScript, destScriptLen);
    outputsPos += destScriptLen;
    outCount++;

    BYTE changeScript[22];
    if (hasChange) {
        changeScript[0] = 0x00;
        changeScript[1] = 0x14;
        memcpy(changeScript + 2, g_app.pubKeyHash160, 20);

        WriteU64LE(outputsBuf + outputsPos, changeSats);
        outputsPos += 8;
        outputsPos += WriteCompactSize(outputsBuf + outputsPos, 22);
        memcpy(outputsBuf + outputsPos, changeScript, 22);
        outputsPos += 22;
        outCount++;
    }

    BYTE hashOutputs[32];
    Sha256d(outputsBuf, outputsPos, hashOutputs);

    BYTE scriptCode[26];
    scriptCode[0] = 0x19;
    scriptCode[1] = 0x76;
    scriptCode[2] = 0xA9;
    scriptCode[3] = 0x14;
    memcpy(scriptCode + 4, g_app.pubKeyHash160, 20);
    scriptCode[24] = 0x88;
    scriptCode[25] = 0xAC;

    BYTE preimage[256];
    DWORD pos = 0;
    WriteU32LE(preimage + pos, 2); pos += 4;
    memcpy(preimage + pos, hashPrevouts, 32); pos += 32;
    memcpy(preimage + pos, hashSequence, 32); pos += 32;
    memcpy(preimage + pos, prevoutLE, 36); pos += 36;
    memcpy(preimage + pos, scriptCode, 26); pos += 26;
    WriteU64LE(preimage + pos, utxoSats); pos += 8;
    memcpy(preimage + pos, seqLE, 4); pos += 4;
    memcpy(preimage + pos, hashOutputs, 32); pos += 32;
    WriteU32LE(preimage + pos, 0); pos += 4;
    WriteU32LE(preimage + pos, 1); pos += 4;

    Sha256d(preimage, pos, outSighash32);

    BYTE tx[512];
    DWORD tpos = 0;
    WriteU32LE(tx + tpos, 2); tpos += 4;
    tx[tpos++] = 0x00;
    tx[tpos++] = 0x01;
    tpos += WriteCompactSize(tx + tpos, 1);
    memcpy(tx + tpos, prevoutLE, 36); tpos += 36;
    tx[tpos++] = 0x00;
    memcpy(tx + tpos, seqLE, 4); tpos += 4;
    tpos += WriteCompactSize(tx + tpos, outCount);
    memcpy(tx + tpos, outputsBuf, outputsPos); tpos += outputsPos;

    if (tpos > *ioUnsignedSegwitTxLen) return FALSE;
    memcpy(outUnsignedSegwitTx, tx, tpos);
    *ioUnsignedSegwitTxLen = tpos;
    return TRUE;
}

static BOOL SignDigestOnCard(const BYTE* digest32, BYTE* outSig, DWORD* outSigLen) {
    SyncSelectedKeySlotFromUI();

    if (!g_app.bConnected && !ConnectCardOnly()) {
        return FALSE;
    }

    if (!g_app.bPinVerified && !VerifyPinFromUI()) {
        AppendLogMsg(MSG_PIN_STOP_SIGN);
        return FALSE;
    }

    BYTE slot = g_app.keySlot;
    BYTE initSignApdu[37];
    initSignApdu[0] = 0x00;
    initSignApdu[1] = 0x80;
    initSignApdu[2] = 0x00;
    initSignApdu[3] = slot;
    initSignApdu[4] = 0x20;
    memcpy(initSignApdu + 5, digest32, 32);

    BYTE resp[512];
    DWORD respLen = sizeof(resp);
    BYTE sw1 = 0, sw2 = 0;

    AppendLogMsg(MSG_SIGN_SEND_DIGEST, slot, slot);
    if (!TransmitAPDUWithGetResponse(initSignApdu, 37, resp, &respLen, &sw1, &sw2)) {
        return FALSE;
    }

    BYTE sigBuf[256];
    DWORD sigPos = 0;
    int chunkNum = 0;

    if (sw1 == 0x90 && sw2 == 0x00 && respLen > 0) {
        BYTE tmp[128];
        DWORD tmpLen = 0;
        if (NormalizePublicKey(resp, respLen, tmp, &tmpLen)) {
            memcpy(sigBuf, tmp, tmpLen);
            sigPos = tmpLen;
        } else {
            memcpy(sigBuf, resp, respLen);
            sigPos = respLen;
        }
    }

    while (sw1 == 0x64 || sw1 == 0x61) {
        BYTE chunkLenReq = (sw2 > 0) ? sw2 : 0x49;
        BYTE nextApdu[5] = { 0x00, 0x86, 0x00, slot, chunkLenReq };
        chunkNum++;

        AppendLogMsg(MSG_SIGN_CHUNK, chunkNum, slot, slot, chunkLenReq);
        BYTE cResp[512];
        DWORD cRespLen = sizeof(cResp);
        if (!TransmitRawAPDU(nextApdu, 5, cResp, &cRespLen) || cRespLen < 2) {
            return FALSE;
        }

        sw1 = cResp[cRespLen - 2];
        sw2 = cResp[cRespLen - 1];
        DWORD cBodyLen = cRespLen - 2;

        if (cBodyLen > 0 && sigPos + cBodyLen < sizeof(sigBuf)) {
            memcpy(sigBuf + sigPos, cResp, cBodyLen);
            sigPos += cBodyLen;
        }
    }

    if (sw1 != 0x90 || sw2 != 0x00 || sigPos == 0) {
        AppendLogMsg(MSG_SIGN_FINAL_ERR, slot, sw1, sw2, (unsigned long)sigPos);
        return FALSE;
    }

    char rawSigBufHex[600];
    BytesToHex(sigBuf, sigPos, rawSigBufHex, sizeof(rawSigBufHex), FALSE);
    AppendLogMsg(MSG_SIG_BUF, slot, (unsigned long)sigPos, rawSigBufHex);

    const BYTE* pSig = sigBuf;
    DWORD finalLen = sigPos;
    if (finalLen >= 3 && pSig[0] == 0x00 && (DWORD)pSig[1] + 2 == finalLen && pSig[2] == 0x30) {
        pSig += 2;
        finalLen -= 2;
    }

    if (!ValidateDerSignature(pSig, finalLen)) {
        AppendLogMsg(MSG_SIG_DER_WARN, slot, (unsigned long)finalLen);
    } else {
        AppendLogMsg(MSG_SIG_DER_OK, slot, pSig[1], (unsigned long)finalLen);
    }

    if (finalLen > *outSigLen) return FALSE;
    memcpy(outSig, pSig, finalLen);
    *outSigLen = finalLen;

    AppendLogMsg(MSG_SIG_EXTRACTED, slot, (unsigned long)*outSigLen);
    return TRUE;
}

static void BroadcastRawTx(const char* rawTxHex) {
    char nodeUrl[256] = { 0 };
    GetSelectedNodeUrl(nodeUrl, sizeof(nodeUrl));

    const char* host = "mempool.space";
    const char* path = "/testnet4/api/tx";

    if (strstr(nodeUrl, "blockstream.info") != NULL) {
        host = "blockstream.info";
    }
    if (strstr(nodeUrl, "/testnet4") != NULL || strstr(nodeUrl, "testnet4") != NULL) {
        path = "/testnet4/api/tx";
    } else if (strstr(nodeUrl, "/testnet") != NULL || strstr(nodeUrl, "testnet") != NULL) {
        path = "/testnet/api/tx";
    } else {
        path = "/api/tx";
    }

    AppendLogMsg(MSG_BCAST_POST, host, path);
    char resp[2048];
    if (!HttpRequestText("POST", host, path, rawTxHex, resp, sizeof(resp))) {
        AppendLogMsg(MSG_BCAST_HTTP_ERR, host);
        return;
    }
    AppendLogMsg(MSG_BCAST_RESP, resp);
}

static void ExecuteSignAndSendFromUI() {
    SyncSelectedKeySlotFromUI();

    BYTE digest[32] = { 0 };
    BYTE unsignedPrefix[512] = { 0 };
    DWORD unsignedPrefixLen = sizeof(unsignedPrefix);
    BOOL builtFromTx = FALSE;

    char txidHex[128] = { 0 };
    char voutStr[32] = { 0 };
    char satsStr[32] = { 0 };
    char destAddr[128] = { 0 };
    char amtStr[32] = { 0 };
    char feeStr[32] = { 0 };

    GetDlgItemTextA(g_hWnd, IDC_EDT_UTXO_TXID, txidHex, sizeof(txidHex));
    GetDlgItemTextA(g_hWnd, IDC_EDT_UTXO_VOUT, voutStr, sizeof(voutStr));
    GetDlgItemTextA(g_hWnd, IDC_EDT_UTXO_SATS, satsStr, sizeof(satsStr));
    GetDlgItemTextA(g_hWnd, IDC_EDT_DEST, destAddr, sizeof(destAddr));
    GetDlgItemTextA(g_hWnd, IDC_EDT_AMOUNT, amtStr, sizeof(amtStr));
    GetDlgItemTextA(g_hWnd, IDC_EDT_FEE, feeStr, sizeof(feeStr));

    unsigned __int64 utxoSats = _strtoui64(satsStr, NULL, 10);
    unsigned __int64 feeSats = _strtoui64(feeStr, NULL, 10);
    unsigned __int64 sendSats = _strtoui64(amtStr, NULL, 10);

    if (destAddr[0] == '\0' && g_app.address[0] != '\0') {
        strcpy(destAddr, g_app.address);
        SetDlgItemTextA(g_hWnd, IDC_EDT_DEST, destAddr);
        AppendLogMsg(MSG_INOUT_AUTO_DEST, destAddr);
    }

    if ((sendSats == 0 || sendSats + feeSats > utxoSats) && utxoSats > feeSats) {
        sendSats = utxoSats - feeSats;
        char amtBuf[32];
        _snprintf(amtBuf, sizeof(amtBuf) - 1, "%I64u", sendSats);
        amtBuf[sizeof(amtBuf) - 1] = '\0';
        SetDlgItemTextA(g_hWnd, IDC_EDT_AMOUNT, amtBuf);
        AppendLogMsg(MSG_INOUT_AUTO_AMT, sendSats, utxoSats, feeSats);
    }

    BYTE txidBe[32];
    BYTE destScript[64];
    DWORD destScriptLen = 0;

    if (HexToBytes(txidHex, txidBe, 32) == 32 &&
        destAddr[0] != '\0' &&
        AddressToScriptPubKey(destAddr, destScript, &destScriptLen)) {

        unsigned int vout = (unsigned int)atoi(voutStr);

        if (BuildSegwitSighashAndTx(
            txidBe, vout, utxoSats,
            destScript, destScriptLen,
            sendSats, feeSats,
            digest, unsignedPrefix, &unsignedPrefixLen)) {

            char digHex[80];
            BytesToHex(digest, 32, digHex, sizeof(digHex), FALSE);
            SetDlgItemTextA(g_hWnd, IDC_EDT_DIGEST, digHex);
            AppendLogMsg(MSG_SIGHASH_AUTO, g_app.keySlot, digHex);
            builtFromTx = TRUE;
        }
    }

    if (!builtFromTx) {
        char digestHex[128] = { 0 };
        GetDlgItemTextA(g_hWnd, IDC_EDT_DIGEST, digestHex, sizeof(digestHex));
        if (HexToBytes(digestHex, digest, 32) != 32) {
            AppendLogMsg(MSG_SIGHASH_STOP);
            return;
        }
        AppendLogMsg(MSG_SIGHASH_MANUAL);
    }

    BYTE derSig[256] = { 0 };
    DWORD derSigLen = sizeof(derSig);
    if (SignDigestOnCard(digest, derSig, &derSigLen)) {
        BYTE normSig[256] = { 0 };
        DWORD normSigLen = sizeof(normSig);
        BOOL wasHighS = FALSE;
        if (NormalizeDerLowS(derSig, derSigLen, normSig, &normSigLen, &wasHighS)) {
            memcpy(derSig, normSig, normSigLen);
            derSigLen = normSigLen;
            if (wasHighS) {
                AppendLogMsg(MSG_LOW_S_APPLIED, g_app.keySlot, (unsigned long)derSigLen);
            }
        }

        char sigHex[600];
        BytesToHex(derSig, derSigLen, sigHex, sizeof(sigHex), FALSE);
        AppendLogMsg(MSG_SIG_DER_HEX, g_app.keySlot, sigHex);

        if (builtFromTx && g_app.hasPubkeyComp) {
            BYTE sigWithHashType[260];
            memcpy(sigWithHashType, derSig, derSigLen);
            sigWithHashType[derSigLen] = 0x01;
            DWORD sigItemLen = derSigLen + 1;

            BYTE witnessBuf[320];
            DWORD wpos = 0;
            witnessBuf[wpos++] = 0x02;
            wpos += WriteCompactSize(witnessBuf + wpos, sigItemLen);
            memcpy(witnessBuf + wpos, sigWithHashType, sigItemLen);
            wpos += sigItemLen;
            wpos += WriteCompactSize(witnessBuf + wpos, 33);
            memcpy(witnessBuf + wpos, g_app.pubkeyComp, 33);
            wpos += 33;

            BYTE fullTx[1024];
            DWORD pos = 0;
            memcpy(fullTx + pos, unsignedPrefix, unsignedPrefixLen);
            pos += unsignedPrefixLen;
            memcpy(fullTx + pos, witnessBuf, wpos);
            pos += wpos;
            WriteU32LE(fullTx + pos, 0);
            pos += 4;

            char rawTxHex[2200];
            BytesToHex(fullTx, pos, rawTxHex, sizeof(rawTxHex), FALSE);
            AppendLogMsg(MSG_RAW_TX_HEX, g_app.keySlot, rawTxHex);

            if (SendDlgItemMessageA(g_hWnd, IDC_CHK_BROADCAST, BM_GETCHECK, 0, 0) == BST_CHECKED) {
                BroadcastRawTx(rawTxHex);
            }
        }

        AppendLogMsg(MSG_CYCLE_DONE, g_app.keySlot);
    }
}

static void RunFullAutoWorkflow() {
    SyncSelectedKeySlotFromUI();
    AppendLogMsg(MSG_AUTO_START, g_app.keySlot);
    if (!ConnectCardOnly()) return;
    if (!VerifyPinFromUI()) return;
    ReadPublicKeyFromCard(TRUE);
}

static void PopulateNodeCombo() {
    HWND hNode = GetDlgItem(g_hWnd, IDC_CMB_NODE);
    if (!hNode) return;
    SendMessageA(hNode, CB_RESETCONTENT, 0, 0);
    SendMessageA(hNode, CB_ADDSTRING, 0, (LPARAM)"https://mempool.space/testnet4/api/tx");
    SendMessageA(hNode, CB_ADDSTRING, 0, (LPARAM)"https://blockstream.info/testnet/api/tx");
    SendMessageA(hNode, CB_ADDSTRING, 0, (LPARAM)"https://mempool.space/testnet/api/tx");
    SendMessageA(hNode, CB_ADDSTRING, 0, (LPARAM)"https://blockstream.info/testnet/api/tx");
    SendMessageA(hNode, CB_ADDSTRING, 0, (LPARAM)"https://mempool.space/testnet/api/tx");
    SendMessageA(hNode, CB_SETCURSEL, 0, 0);
}

static void PopulateSlotCombo() {
    HWND hSlot = GetDlgItem(g_hWnd, IDC_CMB_SLOT);
    if (!hSlot) return;
    SendMessageA(hSlot, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i <= 0x0F; ++i) {
        char buf[8];
        _snprintf(buf, sizeof(buf) - 1, "%02X", i);
        buf[sizeof(buf) - 1] = '\0';
        SendMessageA(hSlot, CB_ADDSTRING, 0, (LPARAM)buf);
    }
    SendMessageA(hSlot, CB_SETCURSEL, 0, 0);
    g_app.keySlot = 0x00;
}

static void PopulateLangCombo() {
    HWND hLang = GetDlgItem(g_hWnd, IDC_CMB_LANG);
    if (!hLang) return;
    SendMessageA(hLang, CB_RESETCONTENT, 0, 0);
    SendMessageA(hLang, CB_ADDSTRING, 0, (LPARAM)"FR");
    SendMessageA(hLang, CB_ADDSTRING, 0, (LPARAM)"EN");
    SendMessageA(hLang, CB_ADDSTRING, 0, (LPARAM)"DE");
    SendMessageA(hLang, CB_ADDSTRING, 0, (LPARAM)"IT");
    SendMessageA(hLang, CB_ADDSTRING, 0, (LPARAM)"ES");
    SendMessageA(hLang, CB_ADDSTRING, 0, (LPARAM)"PT");
    SendMessageA(hLang, CB_SETCURSEL, LANG_FR, 0);
    g_app.lang = LANG_FR;
}

static void CreateUIControls(HWND hWnd) {
    HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    struct CtrlSpec {
        const char* cls;
        const char* text;
        DWORD style;
        int x, y, w, h, id;
    };

    CtrlSpec ctrls[] = {
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 13, 38, 20, 201 },
        { "COMBOBOX", "",                     WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 48, 9, 66, 110, IDC_CMB_PROFILE },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 118, 13, 26, 20, 202 },
        { "COMBOBOX", "",                     WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 144, 9, 44, 150, IDC_CMB_SLOT },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 192, 13, 44, 20, 203 },
        { "COMBOBOX", "",                     WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 236, 9, 46, 140, IDC_CMB_LANG },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 286, 13, 22, 20, 204 },
        { "EDIT",     "2323",                 WS_CHILD | WS_VISIBLE | WS_BORDER | ES_CENTER, 308, 11, 36, 22, IDC_EDT_PIN },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 348, 10, 68, 24, IDC_BTN_UNLOCK_PIN },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 420, 13, 22, 20, 205 },
        { "EDIT",     "94196120",             WS_CHILD | WS_VISIBLE | WS_BORDER | ES_CENTER, 442, 11, 56, 22, IDC_EDT_PUK },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 502, 10, 74, 24, IDC_BTN_UNLOCK_PUK },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 580, 10, 115, 24, IDC_BTN_CONNECT },

        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 44, 98, 20, 206 },
        { "EDIT",     "",                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 112, 42, 462, 22, IDC_EDT_PUBKEY },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 580, 41, 115, 24, IDC_BTN_GETPUB },

        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 74, 128, 20, 207 },
        { "COMBOBOX", "",                     WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL, 142, 71, 432, 130, IDC_CMB_NODE },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 580, 70, 115, 24, IDC_BTN_AUTO_ALL },

        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 103, 108, 20, 208 },
        { "EDIT",     "",                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 122, 101, 452, 22, IDC_EDT_ADDRESS },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 580, 100, 115, 24, IDC_BTN_FETCH_UTXO },

        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 132, 74, 20, 209 },
        { "EDIT",     "",                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 86, 130, 346, 22, IDC_EDT_UTXO_TXID },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 438, 132, 34, 20, 210 },
        { "EDIT",     "0",                    WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 474, 130, 36, 22, IDC_EDT_UTXO_VOUT },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 516, 132, 34, 20, 211 },
        { "EDIT",     "0",                    WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 552, 130, 143, 22, IDC_EDT_UTXO_SATS },

        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 160, 78, 20, 212 },
        { "EDIT",     "",                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 90, 158, 342, 22, IDC_EDT_DEST },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 438, 160, 56, 20, 213 },
        { "EDIT",     "0",                    WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 496, 158, 72, 22, IDC_EDT_AMOUNT },
        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 574, 160, 34, 20, 214 },
        { "EDIT",     "500",                  WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 610, 158, 85, 22, IDC_EDT_FEE },

        { "STATIC",   "",                     WS_CHILD | WS_VISIBLE, 10, 189, 120, 20, 215 },
        { "EDIT",     "",                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 132, 187, 300, 22, IDC_EDT_DIGEST },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 438, 189, 116, 20, IDC_CHK_BROADCAST },
        { "BUTTON",   "",                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 560, 186, 135, 24, IDC_BTN_SIGN_SEND },

        { "EDIT",     "",                     WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL, 10, 218, 685, 242, IDC_EDT_LOG }
    };

    for (size_t i = 0; i < sizeof(ctrls) / sizeof(ctrls[0]); ++i) {
        HWND hCtl = CreateWindowExA(
            0,
            ctrls[i].cls,
            ctrls[i].text,
            ctrls[i].style,
            ctrls[i].x,
            ctrls[i].y,
            ctrls[i].w,
            ctrls[i].h,
            hWnd,
            (HMENU)(INT_PTR)ctrls[i].id,
            GetModuleHandleA(NULL),
            NULL
        );
        if (hCtl && hFont) {
            SendMessageA(hCtl, WM_SETFONT, (WPARAM)hFont, TRUE);
        }
    }

    SendMessageA(GetDlgItem(hWnd, IDC_EDT_PIN), EM_LIMITTEXT, 4, 0);
    SendMessageA(GetDlgItem(hWnd, IDC_EDT_PUK), EM_LIMITTEXT, 8, 0);

    PopulateLangCombo();
    PopulateSlotCombo();
    PopulateNodeCombo();
    ApplyLanguageToUI();
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        g_hWnd = hWnd;
        CreateUIControls(hWnd);
        AppendLogMsg(MSG_BANNER);
        AppendLogMsg(MSG_UI_HINT);
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_CMB_LANG:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                SyncSelectedLanguageFromUI();
                ApplyLanguageToUI();
                char langCode[16] = { 0 };
                GetDlgItemTextA(hWnd, IDC_CMB_LANG, langCode, sizeof(langCode));
                AppendLogMsg(MSG_UI_LANG_SEL, langCode);
            }
            break;

        case IDC_CMB_SLOT:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                SyncSelectedKeySlotFromUI();
                AppendLogMsg(MSG_UI_SLOT_SEL, g_app.keySlot);
                if (g_app.bConnected) {
                    ReadPublicKeyFromCard(FALSE);
                }
            }
            break;

        case IDC_CMB_PROFILE:
            if (HIWORD(wParam) == CBN_SELCHANGE) {
                char prof[64] = { 0 };
                GetDlgItemTextA(hWnd, IDC_CMB_PROFILE, prof, sizeof(prof));
                AppendLogMsg(MSG_UI_PROFILE_SEL, prof);
                HWND hNode = GetDlgItem(hWnd, IDC_CMB_NODE);
                if (hNode) {
                    int sel = (int)SendMessageA(GetDlgItem(hWnd, IDC_CMB_PROFILE), CB_GETCURSEL, 0, 0);
                    if (sel == 1) {
                        SetWindowTextA(hNode, "https://mempool.space/testnet4/api/tx");
                    } else {
                        SetWindowTextA(hNode, "https://mempool.space/api/tx");
                    }
                }
                if (g_app.hasPubkeyComp) {
                    UpdateDerivedAddressFromPubkey();
                }
            }
            break;

        case IDC_CMB_NODE:
            if (HIWORD(wParam) == CBN_SELCHANGE || HIWORD(wParam) == CBN_EDITCHANGE) {
                char nodeUrl[256] = { 0 };
                GetSelectedNodeUrl(nodeUrl, sizeof(nodeUrl));
                BOOL bTest = (strstr(nodeUrl, "testnet") != NULL || strstr(nodeUrl, "signet") != NULL);
                HWND hProf = GetDlgItem(hWnd, IDC_CMB_PROFILE);
                if (hProf) {
                    SendMessageA(hProf, CB_SETCURSEL, bTest ? 1 : 0, 0);
                }
                if (g_app.hasPubkeyComp) {
                    UpdateDerivedAddressFromPubkey();
                }
            }
            break;

        case IDC_BTN_UNLOCK_PIN:
            if (VerifyPinFromUI()) {
                ReadPublicKeyFromCard(TRUE);
            }
            break;

        case IDC_BTN_UNLOCK_PUK:
            UnlockWithPukFromUI();
            break;

        case IDC_BTN_CONNECT:
            if (ConnectCardOnly() && g_app.bPinVerified) {
                ReadPublicKeyFromCard(TRUE);
            } else if (g_app.bConnected) {
                ReadPublicKeyFromCard(TRUE);
            }
            break;

        case IDC_BTN_GETPUB:
            ReadPublicKeyFromCard(FALSE);
            break;

        case IDC_BTN_FETCH_UTXO:
            FetchUtxoForAddress();
            break;

        case IDC_BTN_SIGN_SEND:
            ExecuteSignAndSendFromUI();
            break;

        case IDC_BTN_AUTO_ALL:
            RunFullAutoWorkflow();
            break;
        }
        return 0;

    case WM_DESTROY:
        DisconnectCardInternal();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    const char* clsName = "VexriumFaucetWin32Class";
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = clsName;

    if (!RegisterClassA(&wc)) {
        return 1;
    }

    HWND hWnd = CreateWindowExA(
        0,
        clsName,
        "Vexrium Faucet - PC/SC T=0",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        715,
        512,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!hWnd) {
        return 1;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return (int)msg.wParam;
}