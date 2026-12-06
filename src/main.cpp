#include "LoRaWan_APP.h"
#include "Arduino.h"

// ---------- Configuration RF ----------
#define RF_FREQUENCY            433000000
#define TX_OUTPUT_POWER         5
#define LORA_BANDWIDTH          0
#define LORA_SPREADING_FACTOR   7
#define LORA_CODINGRATE         1
#define LORA_PREAMBLE_LENGTH    8
#define LORA_SYMBOL_TIMEOUT     0
#define LORA_FIX_LENGTH_PAYLOAD_ON false
#define LORA_IQ_INVERSION_ON    false

#define BUFFER_SIZE             64
char txpacket[BUFFER_SIZE];
char rxpacket[BUFFER_SIZE];

static RadioEvents_t RadioEvents;
void OnTxDone(void);
void OnTxTimeout(void);
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr);
void prepareAndSend();

// -----------------------------------------------------------------------------
// SYNC WORDS
// -----------------------------------------------------------------------------
#define SYNC_LOCAL   0x18  // SyncWord pour réception → toujours actif
#define SYNC_REMOTE  0x35   // SyncWord temporaire pour TX vers un destinataire spécifique
// -----------------------------------------------------------------------------

double txNumber = 0.0;
unsigned long lastSendMillis = 0;
unsigned long interval = 5000; // 5 sec
volatile bool txBusy = false;

void setup() {
    Serial.begin(115200);
    Serial.println("[SETUP] Initialisation");

    RadioEvents.TxDone    = OnTxDone;
    RadioEvents.TxTimeout = OnTxTimeout;
    RadioEvents.RxDone    = OnRxDone;

    Radio.Init(&RadioEvents);
    Radio.SetChannel(RF_FREQUENCY);

    // AU DÉMARRAGE : RX avec SYNC_LOCAL
    Radio.SetSyncWord((uint8_t)SYNC_LOCAL);

    // Configuration TX
    Radio.SetTxConfig(MODEM_LORA, TX_OUTPUT_POWER, 0,
                      LORA_BANDWIDTH, LORA_SPREADING_FACTOR, LORA_CODINGRATE,
                      LORA_PREAMBLE_LENGTH, LORA_FIX_LENGTH_PAYLOAD_ON,
                      true, 0, 0, LORA_IQ_INVERSION_ON, 3000);

    // Configuration RX
    Radio.SetRxConfig(MODEM_LORA, LORA_BANDWIDTH, LORA_SPREADING_FACTOR,
                      LORA_CODINGRATE, 0, LORA_PREAMBLE_LENGTH,
                      LORA_SYMBOL_TIMEOUT, LORA_FIX_LENGTH_PAYLOAD_ON,
                      0, true, 0, 0, LORA_IQ_INVERSION_ON, true);

    // Démarrage en envoi pour la première fois
    Serial.println("[SETUP] Start in TX mode");
    prepareAndSend();
    lastSendMillis = millis();
}

void loop() {
    Radio.IrqProcess();

    unsigned long now = millis();

    // ENVOI AUTOMATIQUE
    if (!txBusy && (now - lastSendMillis >= interval)) {
        prepareAndSend();
        lastSendMillis = now;
    }

    delay(1);
}

// -----------------------------------------------------------------------------
// ENVOI : changement temporaire vers SYNC_REMOTE
// -----------------------------------------------------------------------------
void prepareAndSend() {
    if (txBusy) return;

    txNumber += 0.01;
    snprintf(txpacket, BUFFER_SIZE, "Salut ! #%0.2f", txNumber);

    Serial.printf("\r\n[TX] Envoi : \"%s\"\r\n", txpacket);

    // Sleep avant de changer le SyncWord
    Radio.Sleep();

    // Pendant l'envoi → SyncWord du destinataire
    Radio.SetSyncWord((uint8_t)SYNC_REMOTE);
    delay(1);

    Radio.Send((uint8_t*)txpacket, strlen(txpacket));
    txBusy = true;
}

// -----------------------------------------------------------------------------
// CALLBACK → émission terminée
// -----------------------------------------------------------------------------
void OnTxDone(void) {
    Serial.println("[TX] Done");
    txBusy = false;

    Radio.Sleep();

    // Retour en mode réception avec SYNC_LOCAL
    Radio.SetSyncWord((uint8_t)SYNC_LOCAL);
    delay(1);
    Radio.Rx(0);
}

void OnTxTimeout(void) {
    Serial.println("[TX] Timeout");
    txBusy = false;

    Radio.Sleep();
    Radio.SetSyncWord((uint8_t)SYNC_LOCAL);
    delay(1);
    Radio.Rx(0);
}

// -----------------------------------------------------------------------------
// RÉCEPTION (SYNC_LOCAL actif uniquement)
// -----------------------------------------------------------------------------
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr) {
    size = (size > BUFFER_SIZE - 1) ? (BUFFER_SIZE - 1) : size;
    memcpy(rxpacket, payload, size);
    rxpacket[size] = '\0';

    Radio.Sleep();

    Serial.printf("\r\n[RX] Message reçu : \"%s\" | RSSI=%d | SNR=%d\n", rxpacket, rssi, snr);

    // On reste en mode réception pour écouter uniquement SYNC_LOCAL
    Radio.Rx(0);
}
