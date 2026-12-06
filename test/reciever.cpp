#include "LoRaWan_APP.h"
#include "Arduino.h"

// 🔧 Paramètres RF (433 MHz)
#define RF_FREQUENCY                                433000000 // Hz
#define TX_OUTPUT_POWER                             5         // dBm

#define LORA_BANDWIDTH                              0         // 125 kHz
#define LORA_SPREADING_FACTOR                       7         // SF7
#define LORA_CODINGRATE                             1         // 4/5
#define LORA_PREAMBLE_LENGTH                        8
#define LORA_SYMBOL_TIMEOUT                         0
#define LORA_FIX_LENGTH_PAYLOAD_ON                  false
#define LORA_IQ_INVERSION_ON                        false

#define BUFFER_SIZE                                 30

// <-- Sync word (doit être identique sur émetteur et récepteur) -->
#define SYNCWORD                                    0x18

char txpacket[BUFFER_SIZE];
char rxpacket[BUFFER_SIZE];

static RadioEvents_t RadioEvents;
void OnTxDone(void);
void OnTxTimeout(void);
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr);

double txNumber = 0.0;

// millis() timing
unsigned long lastSendMillis = 0;
unsigned long interval = 2000; // 2s par défaut (tu peux randomiser si tu veux)

// évite d'envoyer plusieurs fois en même temps
volatile bool txBusy = false;

void setup() {
    Serial.begin(115200);
    Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

    // Callbacks
    RadioEvents.TxDone = OnTxDone;
    RadioEvents.TxTimeout = OnTxTimeout;
    RadioEvents.RxDone = OnRxDone;

    Radio.Init(&RadioEvents);
    Radio.SetChannel(RF_FREQUENCY);

    // Appliquer le sync word
    Radio.SetSyncWord((uint8_t)SYNCWORD);

    // Config TX
    Radio.SetTxConfig(MODEM_LORA, TX_OUTPUT_POWER, 0,
                      LORA_BANDWIDTH, LORA_SPREADING_FACTOR, LORA_CODINGRATE,
                      LORA_PREAMBLE_LENGTH, LORA_FIX_LENGTH_PAYLOAD_ON,
                      true, 0, 0, LORA_IQ_INVERSION_ON, 3000);

    // Config RX
    Radio.SetRxConfig(MODEM_LORA, LORA_BANDWIDTH, LORA_SPREADING_FACTOR,
                      LORA_CODINGRATE, 0, LORA_PREAMBLE_LENGTH,
                      LORA_SYMBOL_TIMEOUT, LORA_FIX_LENGTH_PAYLOAD_ON,
                      0, true, 0, 0, LORA_IQ_INVERSION_ON, true);

    // Démarre en écoute continue
    Serial.println("[SETUP] Démarrage -> écoute continue");
    Radio.Rx(0); // 0 = RX continu
    lastSendMillis = millis();
}

void loop() {
    // Toujours traiter les IRQ radio
    Radio.IrqProcess();

    // Contrôle non-bloquant de l'envoi (millis)
    unsigned long now = millis();
    if (!txBusy && (now - lastSendMillis >= interval)) {
        // Préparer le paquet
        txNumber += 0.01;
        snprintf(txpacket, BUFFER_SIZE, "Salut, c'est Zina ! #%0.2f", txNumber);
        Serial.printf("\r\n[TX] Envoi : \"%s\" (len=%d)\r\n", txpacket, strlen(txpacket));

        // Si le radio est en RX, mettre en veille avant d'envoyer pour éviter conflit matériel
        Radio.Sleep();
        // Lancer l'envoi (asynchrone)
        Radio.Send((uint8_t *)txpacket, strlen(txpacket));
        txBusy = true;
        lastSendMillis = now;

        // option : randomiser l'intervalle (similaire à ton exemple)
        // interval = random(2000) + 1000; // décommenter si tu veux 1-3s aléatoire
    }

    // petite pause CPU (facultative)
    delay(1);
}

// ✅ Événements
void OnTxDone(void) {
    Serial.println("[TX] Done → Restart RX");
    txBusy = false;
    // Reprendre l'écoute continue après émission
    Radio.Rx(0);
}

void OnTxTimeout(void) {
    Radio.Sleep();
    Serial.println("[TX] Timeout → Retry later");
    txBusy = false;
    // Remettre en écoute pour recevoir des paquets
    Radio.Rx(0);
}

void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr) {
    // Sécurisation taille
    size = (size > BUFFER_SIZE - 1) ? (BUFFER_SIZE - 1) : size;

    // Copie et terminaison
    memcpy(rxpacket, payload, size);
    rxpacket[size] = '\0';

    // Arrête temporairement le RX pour traitement
    Radio.Sleep();

    // Affiche seulement le message reçu (pas RSSI/SNR)
    Serial.printf("\r\n[RX] Message reçu : \"%s\"\r\n", rxpacket);

    // Remet en écoute continue
    Radio.Rx(0);


}
