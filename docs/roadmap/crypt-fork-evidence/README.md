# R8.2 — bivio della Cripta

![La schermata del bivio nel renderer LVGL a 466 × 466](../../img/hero_rig/guida-cripta.png)

Il bivio apre ogni nuova discesa dal primo piano. Entrambi i passaggi costano 2 Stamina. Dopo la scelta, le due vie offrono un passaggio verso il mercante e il resto del piano. Sul lato del Guardiano si può anche scegliere un’altra lotta e puntare al forziere.

| Ingresso | Effetto all’ingresso | Bonus alle scale alla prima conquista |
|---|---|---|
| Riparo | Recupero del 40% di PV e PM massimi, fino al massimo | Una pozione |
| Guardiano | Uno Scheletro d’élite di livello 1 | Arma non comune +1, equipaggiabile dalla famiglia attiva |

Il bonus si ritira quando si scende o si conferma il ritorno dalle scale. Uno zaino pieno o una scorta di 99 pozioni convertono il bonus in 15 oro. Il record del piano registra l’accredito insieme al resto del profilo. Nelle discese successive il Riparo offre il recupero e il Guardiano assegna le normali ricompense di battaglia.

![Il ritorno al borgo rende raggiungibile l’arma appena ottenuta](../../img/hero_rig/cripta-rientro.png)

## Prove su PC

- Le quattro sequenze LVGL coprono i due passaggi in italiano e inglese. Il percorso del Guardiano passa attraverso una battaglia reale, una ripresa dopo il riavvio, il ritorno al borgo, lo Zaino, l’equipaggiamento e una nuova partenza. [Test dell’interfaccia](../../../firmware/rpg/host/test_device_ui.c)
- I test del core verificano le connessioni tra le stanze, l’accredito una sola volta, la conversione in oro e il caricamento di una discesa con la geometria procedurale precedente. Il salvataggio resta v5. [Regressioni](../../../firmware/rpg/host/test_reliability.c)
- In 64 partite simulate per ognuna delle otto famiglie, con azioni scelte dall’Auto, il Guardiano è superabile dopo il Gelatino iniziale. Entrambe le serie, con timing fisso Bene e Ottimo, hanno prodotto 512 vittorie su 512. Con timing Bene il numero medio di round varia da 2,0 per l’Arciere a 5,9 per il Chierico.

Sul Pocket resta da osservare come si sceglie la via, quanto pesa il costo dello scontro quando si sbaglia il timing e se il bottino invita a iniziare un’altra discesa.
