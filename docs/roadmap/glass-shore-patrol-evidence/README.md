# R8.6 — pattuglia della Riva di Vetro

![Il pulsante della pattuglia alla Riva di Vetro, nel renderer LVGL](../../img/hero_rig/riva-invito-pattuglia.png)

La pattuglia è disponibile appena si sblocca la Riva. Costa 1 Stamina e propone sempre un Gelatino blu e un Granchietto di livello 10. Il Gelatino parte con due cariche. Al primo turno può curare un nemico vivo sotto il 65% dei PV, incluso sé stesso. La cura restituisce un quinto dei PV massimi. I premi seguono le regole degli incontri all’aperto.

![Il bersaglio selezionato identifica il guaritore prima della scelta della mossa](../../img/hero_rig/riva-pattuglia.png)

## Prove su PC

- Il percorso LVGL in italiano e inglese apre la pattuglia, simula un riavvio durante il combattimento e controlla il recupero della Stamina. Passa da un bersaglio all’altro, vince e torna alla Riva. Da lì prova anche un incontro casuale. [Percorso di prova](../../../firmware/rpg/host/preview_hero_rig.c)
- Il core verifica lo sblocco, il costo, la composizione e una cura del Granchietto durante il primo turno. [Regressioni](../../../firmware/rpg/host/test_reliability.c)

### Scelta del bersaglio

Per ogni strategia ho simulato 64 scontri per ciascuna delle otto famiglie. Gli eroi partono al livello 10 con le stesse statistiche, abilità ed equipaggiamento nelle due serie. Lo script usa le azioni dell’Auto e indirizza gli attacchi a bersaglio singolo sul nemico scelto finché resta in vita. L’attacco è sempre «Bene» e una parata su tre è mancata secondo il turno, il seed e l’avversario che agisce.

| Primo bersaglio | Vittorie su 512 | Cure eseguite dal Gelatino | Round medi | PV finali medi |
|---|---:|---:|---:|---:|
| Gelatino blu | 512 | 296 | 2,84 | 70,8% |
| Granchietto | 512 | 434 | 2,86 | 76,8% |

Puntare al guaritore ha ridotto le cure di circa un terzo. Puntare al Granchietto, che infligge più danni, ha lasciato più PV in media. Sul Pocket resta da vedere se i giocatori leggono il ruolo del Gelatino e provano entrambe le strategie.
