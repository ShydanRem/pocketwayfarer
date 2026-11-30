# R8.3 — secondo viaggio nella Cripta

![Il bivio del secondo piano nel renderer LVGL a 466 × 466](../../img/hero_rig/cripta-piano-due.png)

La prima conquista sblocca **Dal piano 2** ai Prati di Lumen. Chi torna al borgo per equipaggiare l’arma del Guardiano può riprendere da lì. Le scale del primo piano conducono allo stesso bivio, mentre l’ingresso principale resta al piano 1. Dopo il Re Gelatino il pulsante rapido porta al piano 6.

| Ingresso | Prime due stanze | Bonus di prima conquista |
|---|---|---|
| Cunicolo | Fontana e mercante | PE del piano |
| Ossario | Scheletro e Pipistrello al livello 2, poi un evento | PE del piano e due minerali |

Entrambi i passaggi costano 2 Stamina per stanza ordinaria. Le due vie raggiungono una fontana comune prima delle scale. Si può passare da un evento al centro o rischiare un forziere sui lati. Il record del piano rende il bonus riscattabile una sola volta, quando si scende o si torna al borgo dalle scale. Se il contatore dei minerali ha meno di due posti liberi, il premio vale 15 oro.

![La forgia mostra che cosa serve per portare l’arma del Guardiano da +1 a +2](../../img/hero_rig/cripta-forgia.png)

## Prove su PC

- I test LVGL in italiano e inglese percorrono il Cunicolo scendendo dalle scale del primo piano. Dal borgo rientrano via scorciatoia con l’arma del Guardiano, vincono nell’Ossario, ricaricano alle scale e passano da +1 a +2 in forgia. [Test dell’interfaccia](../../../firmware/rpg/host/test_device_ui.c)
- Le regressioni del core verificano che il passaggio sia bloccato prima del record, che le mappe procedurali attive si ricarichino e che ritirata, capienza e ripetizione del piano conservino i corretti accrediti. Il formato del salvataggio resta v5. [Regressioni](../../../firmware/rpg/host/test_reliability.c)
- In una simulazione con 64 seed per ciascuna delle otto famiglie, usando le azioni scelte dall’Auto, il personaggio sconfigge il Gelatino e il Guardiano e poi equipaggia l’arma +1. L’Ossario registra 512 vittorie su 512 a «Bene» costante e altrettante a «Ottimo». A «Bene» i round medi vanno da 1,48 per il Mago a 6,05 per il Chierico. I PV medi al termine dello scontro vanno dal 68,9% all’87,0%. [Simulatore di battaglia utilizzato](../../../firmware/rpg/host/test_rpg.c)

Sul Pocket resta da verificare la lettura del bivio al primo sguardo, il ritmo della coppia di nemici con timing irregolare e quanto invogli a tornare in forgia o a scendere subito.
