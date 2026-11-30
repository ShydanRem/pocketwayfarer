# Registro di avanzamento

Aggiornato il 30 novembre 2026. Consegna corrente `0.10.0-preview.15`. [Roadmap operativa](../ROADMAP.md)

## Consegna R1 — atlante delle classi, 0.4.1-preview.1

**Implementato:** atlante nativo da Borgo → … → Classi; 40 schede e otto percorsi di famiglia; abilità dai dati reali; otto illustrazioni base; chiusura touch/BOOT; nessun cambio classe dall'atlante. Le 32 evoluzioni dichiarano il ritratto di famiglia.

**Verifiche host superate:** 80 schede IT/EN, 208 riferimenti alle abilità locali, 16 percorsi; ritorno circolare, selezione di nodi con scorrimento, chiusura, hook PWR/ripresa e confronto del profilo con la simulazione temporale attesa. Sono state prodotte 17 catture native. Suite completa, ASan/UBSan dell'atlante, revisione indipendente di testi/scroll e compilazione ESP-IDF superate. Queste prove non certificano la latenza fisica.

**Distribuzione:** pacchetto locale, quattro documenti HTML, collegamenti, hash e ZIP verificati; nove test Python e cinque JavaScript superati. La pubblicazione ricostruisce tutto dal commit e verifica i download via HTTP. Il risultato di CI e distribuzione è consultabile nel [workflow](https://github.com/ShydanRem/pocketwayfarer/actions/workflows/pages.yml); versione e commit installabili sono identificati da [release.json](https://shydanrem.github.io/pocketwayfarer/firmware/release.json). [Log della consegna](evidence/README.md).

## Copertura, senza sommare categorie diverse

| Categoria | Completamento attuale |
|---|---|
| Regole delle classi classiche | 40/40 già presenti nel core |
| Illustrazioni base R1 | 8/8 importate, mostrate e verificate nell'atlante |
| Illustrazioni specifiche delle evoluzioni | **32/32**, tutte le avanzate e tutte le maestre |
| Nuovi avatar modulari classici | **40/40**, otto basi, sedici avanzate e sedici maestre |
| Fallback legacy delle evoluzioni | 0 classi valide |
| Assetti Lanternbound nel nuovo trattamento | 3/3; sistema separato |
| Luoghi classici ridisegnati | Borgo, cinque regioni e cinque dungeon, fino alla Cittadella Celeste |
| Mostri del Classico ridisegnati | **42/42** |
| Interfacce di servizio del Classico | Mappa, zaino, bottega, forgia e diario aggiornati |
| Nuovo collaudo sul Pocket | Aperto |

## Consegna R2 — rig e otto basi, 0.5.0-preview.1

**R2.0 completato:** prototipo Guerriero/Mago, chiave classe esatta, preset 44/88/176 pixel e cache con proprietà dei widget. Revisione indipendente prima dell'ammissione delle altre sei basi.

**R2.1 completato:** tutti i canali estetici conservati, quattro espressioni e cinque pose distinte; 61.440 combinazioni estetiche, 16 tipi di equipaggiamento/cinque fasce, save v4 e fallback delle 32 evoluzioni verificati. Torso/piedi/accessori restano statistici.

**R2.2 completato su host:** otto costumi nel renderer delle schermate reali. Creazione IT/EN, schede, borgo, equip, dungeon e formazioni fino a tre nemici/boss/élite Lv99; 147 catture, test di continuità e ASan/UBSan superati. Picco immagini 788.618 byte; firmware locale 3,26 MiB su 6 MiB. [Prove e limiti R2](rig-evidence/README.md).

**Variazione motivata:** i tre canali visibili di equipaggiamento sono stati anticipati da R5 perché gli oggetti legacy non erano coerenti con il nuovo corpo. Nessuna nuova meccanica, famiglia, struttura persistente o modifica degli ID. Animazione definitiva con maschere degli arti resta R7; ambienti/mostri/UI restanti R5. Gate hardware aperto.

## Consegna R3.1 — prime otto avanzate, 0.6.0-preview.1

**Completato su host:** Cavaliere(8), Berserker(9), Elementalista(10), Arcanista(11), Ramingo(12), Cecchino(13), Assassino(14), Duellante(15). Ogni ID ha costume/default headwear e illustrazione specifica; nessuna nuova regola o cambio degli ID. Le altre 24 classi mantengono il fallback esplicito.

**Accettazione:** 122.880 combinazioni estetiche, 180.336 composizioni e 400 confronti dei fratelli con elmo identico (minimo 143 pixel alfa distinti sotto la testa); ASan/UBSan superati. Catture native: 281 del rig, 33 dell'atlante, 24 delle promozioni. Sedici promozioni touch IT/EN, 32 tentativi sotto soglia respinti e 16 roundtrip v4, con aspetto ed equipaggiamento invariati rispetto al core. Revisione indipendente colore/grigio, pose, HUD e promozioni superata.

**Correzioni necessarie:** footer della battaglia su due righe per evitare il taglio dei valori a tre cifre; 71.556 pixel opachi dei glifi verificati dentro il cerchio e sotto i piedi, anche con profili livello 99 IT/EN. Layout nemici/comandi separato applicato anche ai costumi legacy: la vecchia barra del nemico singolo attraversava arma/corpo. Il rig rimane 16/40, non si contano nuovi avatar da questa correzione.

**Budget:** firmware locale 3.504.752 byte /3,34 MiB su 6 MiB, picco buffer immagini rig 788.618 byte. [Prove R3.1](advanced-a-evidence/README.md). Posa finale/maschere degli arti restano R7 e il collaudo fisico resta aperto.

## Consegna R3.2 — tutte le avanzate, 0.6.0-preview.2

**Completato su host:** Paladino (16), Sacerdote (17), Campione (18), Mistico (19), Fabbro (20), Alchimista (21), Negromante (22), Stregone (23). R3 è completo: 24/40 avatar modulari e illustrazioni specifiche; solo le sedici maestre restano in fallback. Nessuna modifica alle regole, agli ID o ai salvataggi v4.

**Accettazione:** 184.320 combinazioni estetiche, 270.909 composizioni, 18.240 controlli di continuità e 800 confronti dei fratelli sotto lo stesso elmo (minimo 119 pixel alfa distinti). Catture native: 415 rig, 49 atlante, 48 promozioni, totale 512. Trentadue promozioni touch IT/EN, 64 soglie respinte e 32 roundtrip v4. Revisione indipendente delle otto nuove classi superata; suite e ASan/UBSan verdi.

**Correzione palette:** sette pixel dell'ampolla viola dell'Alchimista ereditavano il colore della pelle. La regione decorativa ora usa un ruolo fisso, con identità palette RGB565+ruolo. Il PNG sorgente resta intatto; 1.444 confronti verificano la cintura fra le cinque carnagioni. Il test rifiuta il vecchio asset con 28 errori attesi. Questa regressione finale e le verifiche dopo la correzione sono state completate dal lead in prosecuzione sequenziale.

**Budget:** firmware locale 3.590.432 byte / 3,42 MiB su 6 MiB; picco immagini rig 788.618 byte. [Prove R3.2](advanced-b-evidence/README.md). Animazioni definitive e collaudo fisico rimangono aperti.

## Consegna R4.1 — prime otto maestre, 0.7.0-preview.1

**Integrati su host:** Cavaliere del Drago (24), Signore della Guerra (25), Arcimago (26), Cronomante (27), Signore delle Bestie (28), Arco della Tempesta (29), Lama Notturna (30), Maestro di Lame (31). Copertura 32/40; le otto maestre 32–39 restano esplicite. Costume, copricapo default e illustrazione specifica; nessuna nuova regola, famiglia o struttura persistente.

**Accettazione:** 245.760 combinazioni estetiche, 361.485 composizioni, 24.320 controlli di continuità e 1.200 confronti sotto lo stesso elmo. La mutazione tier2→1 viene respinta con 16 errori attesi. Catture: 591 rig, 64 atlante, 104 promozioni, totale 759. Trentadue colonne Statistiche IT/EN ai livelli 45/99 sono dentro il cerchio, senza wrap o invasione del canvas avatar.

**Promozioni:** 64 cambi touch e salvataggi riletti, 96 rifiuti sotto soglia. Includono 16 percorsi completi base → avanzata → maestra IT/EN, soglie 44/40 e 45/39 respinte, salto diretto e ramo errato rifiutati; otto ID delle abilità ereditate confrontati anche in battaglia, rank precedenti conservati, reset job 1/xp 0 e termine della via a job 50.

**Correzioni necessarie:** la colonna Statistiche automatica entrava nel canale avatar con i nomi lunghi. Ora usa 260 px centrati a 290, con tutte le quattro righe dentro il cerchio. Le cappe lunghe di Drago/Lama Notturna evitano il taglio rettangolare del braccio con una posa coerente e prese degli oggetti solidali; le maschere articolate restano R7. [Prove R4.1](master-a-evidence/README.md). Animazione definitiva, R5 e collaudo fisico rimangono aperti.

## Consegna R4.2 — tutte le 40 classi

La preview `0.7.0-preview.2` completa Templare (32), Ierofante (33), Gran Maestro (34), Asceso (35), Forgiarune (36), Trasmutatore (37), Signore della Morte (38) ed Evocavuoto (39). Tutti gli ID validi usano costumi modulari e illustrazioni dedicate. Le 32 verifiche dei percorsi base → avanzata → maestra coprono tutti i rami in italiano e inglese, comprese soglie, abilità ereditate e salvataggi v4.

La revisione delle pose ha individuato e corretto strappi nelle vesti di Ierofante, Asceso, Signore della Morte ed Evocavuoto. I test coprono 307.200 combinazioni estetiche, 1.600 confronti sotto lo stesso elmo, 64 casi di Statistiche a livello 45 e 99 e 1.003 catture native. [Prove R4.2](master-b-evidence/README.md).

## Consegna R5.1 — interfaccia del personaggio

La preview `0.8.0-preview.1` porta l’archivio nel Classico. Creazione con indicatore delle otto tappe, scheda eroe leggibile con i nomi lunghi, abilità con gradi separati, carte di promozione e atlante nella stessa palette. Equipaggiamento con nomi degli slot sempre visibili e dettagli coerenti. I due flussi IT/EN attraversano creazione, spesa punti e rimozione/ripristino oggetto fino alla rilettura del salvataggio. [Prove R5.1](classic-ui-evidence/README.md)

## Consegna R5.2 — borgo e prima regione

La preview `0.8.0-preview.2` ridisegna il borgo del Classico e i Prati di Lumen. Le prime **8 specie su 42** usano nuove sagome. I test bilingui seguono il percorso dal borgo all’incontro, selezionano ogni nemico, completano anello e parata, ritirano le ricompense e rileggono il salvataggio. È verificato anche l’ingresso in Cripta dal piano 6. [Catture e prove R5.2](lumen-evidence/README.md)

## Consegna R5.3 — Cripta e navigazione

La mappa distingue il prossimo passo, la stanza attuale, le stanze visitate e quelle ancora da scoprire. I comandi **Esci** e **Scorte** sono sempre nella stessa posizione. Il Mimic e il Re delle Ossa sono integrati con un nuovo fondale. Se torni al borgo dopo aver battuto il Re Gelatino al piano 5, il record sblocca l’ingresso al piano 6. [Catture e prove R5.3](crypt-evidence/README.md)

## Consegna R5.4 — Riva di Vetro e Tempio Sommerso

Il nuovo campo usa ardesia al tramonto e il Tempio usa pietra verde sommersa. Otto specie sono integrate. Campo, battaglie e dungeon usano i controlli già introdotti a Lumen. Il confronto nativo ha portato a scegliere 233 × 233 per entrambi i fondali. Il percorso in IT/EN parte dalla Riva bloccata, attraversa i due boss e si chiude con il Bosco raggiungibile. [Catture, prove e budget](shore-evidence/README.md)

## Consegna R5.5 — Bosco Sussurrante e Radici Antiche

La radura color salvia rende leggibile il Lupo nero. Nelle Radici Antiche spiccano le ali della Fata oscura. Il Ragno tessitore ha una sagoma bassa e ramata, la Regina Ragno ha un addome alto e zampe color avorio. Le prove in italiano e inglese coprono tre bersagli, una trappola, il checkpoint e lo sblocco delle Caverne. [Catture, prove e budget](wood-evidence/README.md)

## Consegna R5.6 — Caverne di Brace e Fucina Infernale

Lava e bagliori restano fuori dalla fascia centrale di battaglia. Le forme del Golem, del Drago di cenere e del Signore dei Demoni risaltano sulla pietra fredda. Il percorso bilingue copre anello d’attacco, intento e parata con touch e BOOT, entrambi i boss e accesso alle Guglie dopo il riavvio. [Catture, prove e budget](ember-evidence/README.md)

## Consegna R5.7 — Guglie del Cielo e Cittadella Celeste

La terrazza lilla e il pavimento verde petrolio lasciano spazio ai gruppi di nemici. Le ultime otto specie comprendono il Custode Celeste e il Drago Stellare. Il giro bilingue verifica il checkpoint, il ritorno al borgo e il record del piano 10 dopo due riavvii. [Catture, prove e budget](sky-evidence/README.md)

## Consegna R5.8 — mappa e interfacce di servizio

Le cinque regioni e il borgo si riconoscono sulla mappa illustrata. Righe adattabili e ritorno coerente via touch e BOOT unificano zaino, bottega, forgia e diario. Le prove bilingui percorrono le cinque regioni, raggiungono l’ultimo oggetto con swipe reali e verificano acquisti, vendita, potenziamento e missione dopo un riavvio. [Catture, prove e budget](services-evidence/README.md)

## Consegna R6.1 — ritmo delle spedizioni

Dal borgo **Parti** apre il primo bivio con l’assetto indicato sul pulsante. Le tracce native IT/EN fissano due seed a parità di Sentinella e confrontano 80 passaggi prima e dopo la modifica. Partenza in un tocco, stesse risorse e stesso bottino, ripristino del bivio dopo il riavvio. Il primo playtest con persone resta da eseguire. [Catture e misure](pacing-evidence/README.md)

## Consegna R6.2 — Sentiero e Bastione

La quarta stanza espone costo, nemico e oro di entrambe le vie. Le prove IT/EN riprendono i due seed di R6.1, con quattro vittorie per via. Verificati soglia di ingresso, riavvio prima e dopo il costo, vecchio Pontile, sconfitta e rientro anticipato con accredito unico. [Tracce e prove](bastion-evidence/README.md)

## Consegna R6.3 — ritorno al borgo

Oro accreditato, quota persa, progetto ed effetto sono leggibili nel riepilogo. La collezione apre il progetto conservato. La Campana del Borgo equipaggiata dal riepilogo dà 12 scudo al primo incontro della spedizione successiva, anche dopo un riavvio. Nel playtest con persone resta da osservare quale obiettivo viene scelto per la seconda spedizione. [Catture e verifiche](return-evidence/README.md)

## Consegna R7.1 — animazione di combattimento in Lanternbound

Nove fotogrammi aggiunti su Sentinella, Piromante e Predone, con armi, tessuti e palette dei tre costumi. Il contatto e il ritorno in posa seguono il tempo salvato. Verificati pausa, riavvio, parata perfetta, movimento ridotto e spazio sopra l’interfaccia a 466 × 466. [Catture e verifiche](combat-poses-evidence/README.md)

## Consegna R7.2a — Paladino e Cavaliere del Drago

Tra carica e contatto cambia l’angolo dell’arma attorno alla presa. In difesa il Paladino avvicina lo scudo. La cappa del Cavaliere del Drago segue il busto attraverso una deformazione continua. I test verificano geometria e prese, tre bersagli a schermo, risveglio durante l’impatto e ritorno al borgo dopo un riavvio completo. [Catture e verifiche](classic-combat-evidence/README.md)

## Consegna R7.2b — arco, bastone e falce

Arciere, Mago e Occultista adottano le nuove pose in tutti i rami. Totale **17 classi su 40**. Il Classico schiera l’eroe a sinistra e fino a tre avversari a destra. In basso si trovano i comandi e le risorse. [Catture e verifiche](classic-weapons-evidence/README.md)

## Consegna R7.2c — pose per tutte le 40 classi

Guerriero, Ladro, Chierico, Monaco e Artefice portano il totale a **40 classi su 40**. Le catture a 466 × 466 mostrano le otto famiglie in combattimento, con gli oggetti equipaggiati e i bersagli nella vista laterale. [Catture e verifiche](classic-all-poses-evidence/README.md)

## Lotto R7.3 in pausa — audio opzionale

1. Verificare connessioni e uscita audio per la scheda Pocket usata dal firmware.
2. Misurare sul dispositivo se pochi effetti di attacco, parata e ricompensa possono convivere con l’input.
3. Se l’uscita è disponibile, integrare volume e muto mantenendo leggibili i segnali visivi.

Il collaudo fisico può procedere in parallelo e serve per la stabile. [Sequenza e criteri](../ROADMAP.md#r6-e-r7--profondità-ritmo-e-feedback)

## R7.4 — ingresso unico e cambio di famiglia

La preview.5 apre direttamente il percorso delle **40 classi**. Creazione, borgo e battaglie mostrano lo stesso eroe. Il cambio di famiglia conserva grado, esperienza di classe e punti abilità. La migrazione legge i salvataggi v1–v4 e mantiene Lanternbound nei Servizi, compresa la spedizione in corso. Il collaudo da fare sul Pocket comprende installazione pulita, aggiornamento con profilo v4, prima battaglia e ritorno a una famiglia già iniziata. [Guida illustrata](../GUIDA.md)

## R7.5 — primo viaggio e campagna

Guida ignorabile e riattivabile, primo Gelatino, apprendimento di attacco e parata e indicazioni per entrare nella Cripta. Mappa e riepiloghi mostrano sblocchi e chiusura della campagna. Una discesa resta reversibile a stamina esaurita. [Catture, prove e limiti](campaign-evidence/README.md)

## R7.6 — ritmo della campagna

La prima conquista di un piano assegna PE all’eroe e alla classe. Gli stessi profili simulati della preview.6 passano da 79,5 a 39 tentativi mediani di incontro nei campi. I Missili arcani usano l’attacco magico. I test nativi coprono entrambe le scelte alle scale, il riavvio e il timing dei missili. [Metodo, risultati e limiti](campaign-pacing-evidence/README.md)

## R7.7 — efficacia e lettura della parata

La parata «Bene» riduce i danni del 45%. L’esito compare sopra l’arena in italiano e inglese. Su 192 profili simulati, da 88 a 128 finali con timing «Bene» costante e da 76 a 116 con parate miste. Il tempo di reazione fisico resta da misurare. [Metodo e catture native](parry-feedback-evidence/README.md)

## R7.8 — progressione del Ladro

L’Agilità può contribuire all’attacco dei pugnali. Il confronto nello Zaino indica l’attacco effettivo del personaggio. Il Ladro passa da 19 a 32 finali su 40 profili simulati con timing «Bene» e da 15 a 26 con parate miste. [Metodo e cattura nativa](rogue-dagger-evidence/README.md)

## R8.1 — protezione del salvataggio

Avvio distinto per profilo assente, valido o illeggibile. Il Pocket mostra l’avviso e lascia disponibile la partizione per il backup in caso di errore. Le prove su PC coprono v5, errori di lettura, avvio, sonno e risveglio. [Cattura e prove](save-recovery-evidence/README.md)

## R8.2 — bivio della Cripta

Il primo piano offre recupero al Riparo o combattimento contro il Guardiano. Il premio della prima conquista arriva alle scale e dal borgo si può aprire lo Zaino, equipaggiare l’arma e ripartire. Le prove LVGL coprono entrambi i passaggi in italiano e inglese. [Catture e bilanciamento](crypt-fork-evidence/README.md)

## R8.3 — secondo viaggio nella Cripta

Dal borgo si ritorna direttamente al secondo piano dopo il primo completamento. Il Cunicolo offre recupero e scorte, l’Ossario un incontro contro due nemici e un premio di prima conquista. Le prove su PC coprono il ciclo dal Guardiano alla forgia in italiano e inglese, oltre al recupero dalle scale con un salvataggio v5. Il prossimo test sul Pocket segue lo stesso percorso e misura se il bivio si legge al primo sguardo e quanto tempo richiede il secondo viaggio. [Catture, simulazione e scenari di prova](crypt-floor-two-evidence/README.md)

## R8.4 — primo boss della Cripta

Il Re Gelatino annuncia lo schianto prima della mossa dell’eroe. La soglia del boss consente di usare le scorte, e la prova su PC verifica Guardia, parata, ripresa e sblocco del piano 6 in italiano e inglese. Sul Pocket resta da misurare se il segnale fa cambiare davvero la mossa e se lo scontro mantiene un buon ritmo. [Catture e confronto con la preview.12](slime-king-evidence/README.md)

## R8.5 — ultimo tratto della Cripta

La conquista del piano 9 apre un accesso al piano 10 e rende più breve il ritorno dopo una sconfitta. Le prove native in italiano e inglese coprono il rientro dalle scale, il riavvio durante l’ultimo scontro e il passaggio diretto alla Riva di Vetro. Sul Pocket resta da osservare come si usano le due scorciatoie e quanto dura un nuovo tentativo. [Catture e scenari di prova](crypt-final-approach-evidence/README.md)

## R8.6 — pattuglia della Riva di Vetro

Il Gelatino blu può curare il Granchietto. Il suo ruolo è visibile prima dell’attacco, così la scelta del bersaglio ha un motivo. Il percorso di prova copre il riavvio, entrambi i bersagli e il ritorno alla Riva dopo la vittoria. Sul Pocket resta da osservare se il segnale viene letto e fa cambiare bersaglio. [Catture e confronto](glass-shore-patrol-evidence/README.md)
