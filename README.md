# Communication LoRa à SyncWord – Heltec WiFi LoRa 32 V3

Projet académique : communication bidirectionnelle entre deux cartes **Heltec WiFi LoRa 32 V3** (ESP32-S3 + SX1262), où chaque carte utilise un **SyncWord** distinct pour filtrer les trames au niveau de la couche radio. Un autre module LoRa présent dans la zone, réglé sur un SyncWord différent, ne reçoit pas les messages échangés.

## Principe de fonctionnement

Chaque nœud possède deux SyncWords :

| Constante | Rôle |
|---|---|
| `SYNC_LOCAL` | SyncWord **de réception** : le nœud n'écoute que les trames portant ce SyncWord. Actif par défaut. |
| `SYNC_REMOTE` | SyncWord **du destinataire** : utilisé temporairement, uniquement pendant l'émission. |

Cycle de fonctionnement d'un nœud :

1. Démarrage : initialisation de la radio, réception configurée avec `SYNC_LOCAL`.
2. Toutes les 5 secondes : la radio passe en veille, le SyncWord bascule sur `SYNC_REMOTE`, puis le message `Salut ! #0.01`, `#0.02`... est envoyé.
3. À la fin de l'émission (`OnTxDone`) ou en cas de timeout (`OnTxTimeout`) : retour au SyncWord `SYNC_LOCAL` et réception continue (`Radio.Rx(0)`).
4. À la réception d'un message (`OnRxDone`) : affichage sur le port série avec le RSSI et le SNR, puis retour en écoute.

```
   Carte A                              Carte B
 LOCAL  = 0x18                        LOCAL  = 0x35
 REMOTE = 0x35  ── émet avec 0x35 ──► écoute avec 0x35
 écoute avec 0x18 ◄── émet avec 0x18 ── REMOTE = 0x18
```

### Configuration des deux cartes

Le même code est flashé sur les deux cartes, mais **les deux valeurs doivent être inversées sur la carte B** :

| | `SYNC_LOCAL` | `SYNC_REMOTE` |
|---|---|---|
| **Carte A** | `0x18` | `0x35` |
| **Carte B** | `0x35` | `0x18` |

## Paramètres radio

| Paramètre | Valeur |
|---|---|
| Fréquence | 433 MHz (`433000000`) |
| Puissance d'émission | 5 dBm |
| Bande passante | 125 kHz (`LORA_BANDWIDTH 0`) |
| Facteur d'étalement | SF7 |
| Coding rate | 4/5 (`LORA_CODINGRATE 1`) |
| Préambule | 8 symboles |
| Intervalle d'envoi | 5 s |
| Taille max. du buffer | 64 octets |

> Vérifiez que votre carte est bien la version **433 MHz** (il existe aussi une version 863–928 MHz) et que cette bande est autorisée dans votre pays pour la puissance utilisée.

## Matériel

- 2 × Heltec WiFi LoRa 32 V3
- 2 antennes LoRa adaptées à 433 MHz (ne jamais émettre sans antenne)
- 2 câbles USB-C

## Logiciel

- [Visual Studio Code](https://code.visualstudio.com/) + extension [PlatformIO IDE](https://platformio.org/)
- Bibliothèque Heltec utilisée par le projet (`LoRaWan_APP.h`) : **Heltec ESP32 Dev-Boards**, déclarée dans `platformio.ini`

Exemple de `platformio.ini` :

```ini
[env:heltec_wifi_lora_32_V3]
platform = espressif32
board = heltec_wifi_lora_32_V3
framework = arduino
monitor_speed = 115200
lib_deps =
    heltecautomation/Heltec ESP32 Dev-Boards
```

## Installation et utilisation

1. Cloner le dépôt :
   ```bash
   git clone https://github.com/VOTRE_UTILISATEUR/VOTRE_DEPOT.git
   cd VOTRE_DEPOT
   ```
2. Ouvrir le dossier dans VS Code (PlatformIO installe automatiquement les dépendances).
3. **Carte A** : laisser `SYNC_LOCAL 0x18` et `SYNC_REMOTE 0x35`, puis téléverser :
   ```bash
   pio run -t upload
   ```
4. **Carte B** : dans `src/main.cpp`, inverser les valeurs (`SYNC_LOCAL 0x35`, `SYNC_REMOTE 0x18`), brancher la deuxième carte et téléverser de nouveau.
5. Ouvrir le moniteur série sur chaque carte :
   ```bash
   pio device monitor -b 115200
   ```

### Exemple de sortie série

```
[SETUP] Initialisation
[SETUP] Start in TX mode

[TX] Envoi : "Salut ! #0.01"
[TX] Done

[RX] Message reçu : "Salut ! #0.01" | RSSI=-42 | SNR=9
```
- **RSSI** : puissance du signal reçu, en dBm (plus proche de 0 = signal plus fort).
- **SNR** : rapport signal/bruit, en dB (positif = signal au-dessus du bruit ; LoRa décode jusqu'à environ -7,5 dB en SF7).

## Structure du projet

```
.
├── src/
│   └── main.cpp        # Code principal (TX/RX avec SyncWord)
├── include/
├── lib/
├── platformio.ini      # Configuration PlatformIO
└── README.md
```

## Limites et remarques

- **Le SyncWord n'est pas un mécanisme de sécurité.** Il filtre les trames au niveau radio, mais un attaquant peut les capter avec un récepteur configuré sur le bon SyncWord, ou en balayant les valeurs possibles. Les messages sont envoyés **en clair**. Pour une vraie confidentialité, ajouter un chiffrement applicatif (par exemple AES) au-dessus.
- Sur les puces SX126x, seuls certains bits de l'octet de SyncWord sont réellement significatifs ; deux valeurs proches peuvent donc donner le même mot de synchronisation effectif. Choisissez des valeurs bien différentes (comme `0x18` et `0x35`) et testez l'isolation en pratique.
- La communication est **half-duplex** : pendant l'émission, la carte n'écoute pas.
- Les deux cartes émettent toutes les 5 s sans contrôle de canal : des collisions occasionnelles sont possibles.

## Améliorations possibles

- Chiffrement AES des messages
- Accusés de réception (ACK) et retransmission
- Affichage sur l'écran OLED de la carte
- Intervalle d'envoi aléatoire pour limiter les collisions

## Auteur

Projet réalisé dans le cadre de : TP Communication embarqué / Faculté des sciences de Bizerte / 2025/2026.
Auteur : Jemai khaled
