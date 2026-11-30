# Aggiornamenti, backup e ripristino

Il profilo è nella flash del Pocket, non nel browser. Pocket Wayfarer salva in una partizione dedicata, chiamata `wf_nvs`; la pagina di installazione non riceve né carica il tuo eroe su un server.

## Aggiornare Pocket Wayfarer

1. Metti il gioco in pausa e usa PWR per far salvare il profilo prima di procedere.
2. Se il profilo è importante, esegui il backup descritto sotto.
3. Nell’installer usa il pacchetto completo e lascia **Erase device** disattivato.
4. Al termine, riavvia normalmente. Puoi riprendere una spedizione interrotta da **Borgo → Servizi → Riprendi spedizione**.

Questa regola vale per le build Pocket Wayfarer con il layout corrente. Il pacchetto scrive bootloader, tabella partizioni e applicazione; non contiene file destinati a `wf_nvs`, a `0x610000` per `0x40000` byte. La build controlla che gli intervalli scritti non si sovrappongano a quella partizione.

**Una cancellazione completa elimina anche i salvataggi.** L’opzione viene proposta dal dialogo e resta una scelta dell’utente; il sito non la attiva automaticamente.

## Cambiare gioco, per esempio da TamaPoke

Installare Pocket Wayfarer sostituisce il firmware precedente e la sua tabella partizioni. Un profilo di un altro gioco non è compatibile con Pocket Wayfarer. Conservare soltanto la nostra `wf_nvs` non protegge i dati di un firmware che usa un layout diverso.

Per poter tornare al gioco precedente, conserva **un backup completo della flash da 16 MB**, oltre ai file eventualmente presenti sulla sua microSD e alle istruzioni di ripristino di quel progetto. La microSD non è usata da questa build di Pocket Wayfarer.

## Preparare esptool

I comandi seguenti usano esptool 4.x e non vengono eseguiti dalla pagina web. Installa Python sul computer e, in un ambiente Python adatto:

```sh
python -m pip install esptool==4.11.0
```

Sostituisci `PORTA` con la porta reale. Chiudi gli altri programmi che la stanno usando. Se la connessione non riesce, segui [la guida USB/recovery](RISOLUZIONE-PROBLEMI.md#la-porta-usb-non-compare) prima di cancellare dati.

### Backup del solo profilo Pocket Wayfarer

Per il layout corrente:

```sh
python -m esptool --chip esp32s3 --port PORTA read_flash 0x610000 0x40000 pocketwayfarer-save.bin
```

Il risultato deve avere **262.144 byte**: è l’intera partizione, non il solo blob dell’eroe. Contiene i dati di gioco delle build che usano questa partizione. Conserva una copia separata e annota versione del firmware e data.

### Backup completo prima di cambiare firmware

```sh
python -m esptool --chip esp32s3 --port PORTA read_flash 0x0 0x1000000 pocket-completo.bin
```

Il risultato deve avere **16.777.216 byte**. Include firmware, partizioni e dati; può contenere anche configurazioni del gioco precedente. Conservalo localmente e non allegarlo automaticamente a una segnalazione pubblica.

## Ripristinare

Per ripristinare il solo profilo, usa lo stesso dispositivo e una build Pocket Wayfarer compatibile con quel layout e formato. Prima conserva un backup dello stato attuale. Il seguente comando **sostituisce i dati correnti nella partizione di gioco**:

```sh
python -m esptool --chip esp32s3 --port PORTA write_flash 0x610000 pocketwayfarer-save.bin
```

Un backup completo si riscrive a `0x0`, seguendo le impostazioni flash e le istruzioni del firmware da cui proviene. Ripristina anche il vecchio firmware e il vecchio layout: non è un’importazione di progressi dentro il gioco nuovo.

## Formati e riavvio

La versione corrente scrive **v5** e legge v1–v4. Il blob RPG v5 occupa **2.872 byte** con header e CRC. I 64 byte aggiunti memorizzano la progressione delle famiglie. Per il ripristino via esptool serve il backup dell’intera partizione NVS.

| Situazione | Comportamento |
|---|---|
| Lanternbound, PWR o riavvio | Ripristina la fase salvata in pausa. Dopo un riavvio apri la spedizione da Servizi. Riprendi concede 650 ms. |
| Riavvio durante il confronto di una reliquia | Riapre le due proposte con l’assetto intatto. La sostituzione è salvata soltanto dopo la conferma. |
| Riavvio durante una battaglia classica non conclusa | Ripristina lo stato precedente all’ingresso e ripropone l’incontro, con consumabili e risorse coerenti. |
| Risultato classico già pagato | Ricostruisce la navigazione senza assegnare di nuovo il premio. |
| Profilo v1–v4 | Conserva eroe, classe attiva, equipaggiamento e spedizione salvata. |
| Guida del primo viaggio | Le lezioni apprese usano spazio già riservato nel v5. I profili delle versioni precedenti possono attivare la guida dalle opzioni. |
| Ritorno a una versione precedente | Ripristina anche un backup del profilo compatibile con quel firmware. |

## Se compare «Salvataggio illeggibile»

![Schermata bilingue di recupero del salvataggio](img/hero_rig/salvataggio-protetto.png)

Da `0.10.0-preview.10`, l’avvio mostra questo avviso se trova un profilo danneggiato, di formato sconosciuto o inaccessibile. Il firmware evita la formattazione automatica della partizione di gioco e sospende la creazione dell’eroe.

1. Riavvia il Pocket normalmente. Se l’errore era temporaneo, il profilo riprende al borgo o nel dungeon.
2. Se l’avviso torna, salva una copia della partizione `wf_nvs` con la procedura di backup sopra. Se stavi cambiando firmware o layout, conserva l’intera flash da 16 MB.
3. Per riprendere, usa un backup leggibile con una build compatibile. Se l’avviso è comparso dopo un aggiornamento, annota le due versioni e conserva il file di backup sul tuo computer.
