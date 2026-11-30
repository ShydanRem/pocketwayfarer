# R8.4 — Re Gelatino

![La soglia del boss nel renderer LVGL a 466 × 466](../../img/hero_rig/re-gelatino-soglia.png)

Al piano 5 il nodo **Boss** apre una soglia con il ritmo del Re Gelatino e l’accesso alle scorte. La schermata permette di tornare alla mappa. Il combattimento parte alla conferma. Entrare nella sala del boss costa zero Stamina.

Il Re Gelatino esegue due rimbalzi e poi uno schianto. Lo stesso conteggio governa l’avviso e la mossa del boss. Uno stordimento gli fa saltare il turno e conserva la carica. Guardia dimezza il danno e recupera PM. La parata resta disponibile. Un riavvio durante lo scontro riporta alla stanza precedente, con le scorte consumate prima della conferma. La conquista registra il piano 5 sia tornando al borgo sia scendendo.

![Lo schianto annunciato e il pulsante Guardia nel renderer LVGL](../../img/hero_rig/re-gelatino-schianto.png)

## Prove su PC

- La prova LVGL in italiano e inglese apre la soglia, torna alla mappa e consuma una pozione prima della conferma. Verifica il riavvio, due rimbalzi e uno schianto, il ripristino del segnale dopo il sonno, la parata via BOOT, la vittoria e il checkpoint del piano 6. [Test dell’interfaccia](../../../firmware/rpg/host/test_device_ui.c)
- La prova del core esegue due cicli completi, confronta lo schianto difeso e scoperto a parità di seed e verifica che lo stordimento conservi la carica. La struttura del salvataggio resta v5. [Test del core](../../../firmware/rpg/host/test_rpg.c)

### Simulazione comparativa

Per ogni variante ho simulato 64 scontri per ciascuna delle otto famiglie. L’eroe parte al livello 5 con lo stesso equipaggiamento e le stesse scorte in tutte le varianti, contro un boss di livello 7. Lo script usa le scelte dell’Auto, attacchi a «Bene» e un errore di parata ogni tre round con fase iniziale variata per seed. Nella terza variante sostituisce la mossa dell’eroe con Guardia sugli schianti annunciati, eccetto quando l’Auto sceglie un consumabile o al boss resta al massimo un quinto dei PV.

| Variante | Vittorie su 512 | Round medi | PV finali medi |
|---|---:|---:|---:|
| Preview.12, mosse dell’Auto | 245 | 15,69 | 21,8% |
| Preview.13, mosse dell’Auto | 333 | 16,88 | 29,3% |
| Preview.13, Guardia sugli schianti | 439 | 20,63 | 39,0% |

Le medie includono gli scontri persi. Il confronto misura gli esiti con un ritmo di input ripetibile. Il collaudo sul Pocket deve ancora verificare se il segnale si legge in tempo, quando il giocatore sceglie di rischiare e quanto dura lo scontro.
