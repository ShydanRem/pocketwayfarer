# R8.5 — ultimo tratto della Cripta

![I due accessi rapidi ai Prati di Lumen nel renderer LVGL a 466 × 466](../../img/hero_rig/cripta-piano-dieci.png)

La scelta alle scale del piano 9 registra la prima conquista e apre **Dal piano 10**. Puoi continuare subito oppure tornare al borgo e ripartire dal decimo piano. Restano disponibili l’ingresso principale e l’accesso al sesto. Chi aggiorna da un salvataggio v5 con record di almeno 9 trova subito la nuova scelta.

Ripartendo dal borgo, la scorciatoia evita i quattro piani dal 6 al 9, ciascuno con quattro stanze ordinarie da 2 Stamina. Il percorso risparmia quindi 16 stanze e 32 Stamina rispetto al rientro dal piano 6. Si entra all’inizio del piano 10, dove restano da attraversare le stanze prima del Re delle Ossa.

![Il riepilogo della prima vittoria contro il Re delle Ossa porta alla Riva di Vetro](../../img/hero_rig/cripta-riva.png)

## Prove su PC

- Il percorso LVGL in italiano e inglese parte dal checkpoint del piano 6, usa una situazione di prova all’ultima stanza del piano 9 e ricarica alle scale. Dopo il ritorno al borgo entra al piano 10, attraversa le quattro stanze, ricarica alla soglia del boss e lo sconfigge. Dal riepilogo apre la Riva di Vetro. [Percorso di prova](../../../firmware/rpg/host/preview_hero_rig.c)
- Il core verifica che uscire prima delle scale lasci l’accesso bloccato, che entrambe le scelte alle scale registrino i PE una sola volta, che un tentativo interrotto conservi l’accesso e che il record di un’altra isola non lo sblocchi. [Regressioni](../../../firmware/rpg/host/test_reliability.c)
- Il test della campagna percorre ogni piano di tutti e cinque i dungeon. [Test della campagna](../../../firmware/rpg/host/test_rpg.c)

Sul Pocket resta da misurare il tempo fra un tentativo e il successivo, e se la via verso la nuova isola è chiara al primo sguardo.
