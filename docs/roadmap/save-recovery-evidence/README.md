# R8.1 — protezione del salvataggio

![Schermata di recupero in italiano e inglese sul display a 466 × 466](../../img/hero_rig/salvataggio-protetto.png)

La partizione del profilo è `wf_nvs`. La preview.10 distingue l’assenza del profilo dagli errori di inizializzazione o lettura. Se il profilo esiste ma il decoder non lo accetta, compare lo stesso avviso. L’avvio lascia la partizione disponibile per il backup e la creazione dell’eroe si apre solo quando la chiave del profilo risulta assente.

| Caso su PC | Risultato |
|---|---|
| RPG, salvataggio v5 con CRC errato, vuoto o di versione futura | Avviso di recupero. Touch e BOOT non aprono la creazione dell’eroe. Spegnimento e risveglio non scrivono il profilo. |
| RPG, errore di accesso segnalato dalla piattaforma | Stesso avviso. Un riavvio con un profilo valido riapre il borgo. |
| RPG, profilo assente | Titolo con **Nuova avventura**. |
| Compagno v0.1, profilo illeggibile | L’avviso resta dopo BOOT e risveglio. Le scritture restano a zero durante il recupero. |
| Avvio desktop SDL con file corrotto, vuoto o troppo grande | L’app si chiude regolarmente nel test di avvio. I tre file conservano lo stesso SHA-256. |
| Codec v5 della preview.9 e della preview.10 | Lo stesso profilo di prova conserva tutti i 2.872 byte dopo lettura e scrittura in entrambe le direzioni. Il profilo include classe attiva, equipaggiamento, progressi di un’altra famiglia, guida e una spedizione. |

I test di visualizzazione eseguono la stessa UI LVGL del firmware. Le build per ESP32-S3 verificano anche il percorso di avvio del firmware, compilato per RPG e compagno. [Regressione RPG](../../../firmware/rpg/host/test_device_ui.c) · [Regressione del compagno](../../../firmware/pet/host/preview.c)

Sul Pocket restano da eseguire l’aggiornamento via USB da un salvataggio della preview.9, la prova di ripristino da un backup noto e l’osservazione di sonno, risveglio e comandi durante una partita. [Istruzioni di backup e ripristino](../../SALVATAGGI.md) · [Collaudo sul dispositivo](../../FIRMWARE.md#collaudo)
