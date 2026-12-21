# Claude Run · Dal tasto al pixel sulla LandTiger

Guida di studio per [Dino.uvprojx](Dino/Dino.uvprojx) · 20 dicembre 2026  
Riferimenti nella traccia del corso alle pagine 1–3 per consegna e AI, 4–5 per le regole.

Il gioco si chiama **Claude Run**. Il progetto Keil conserva il nome `Dino`, così puoi riaprire lo stesso file. La mascotte corre su uno sfondo crema. Il logo arancione emerge dal suolo in due misure. Un triangolo giallo con il punto esclamativo vola appena sopra il terreno. Per il logo basso basta un salto, per gli altri due devi saltare di nuovo in aria.

**Provalo su Linux.** Dalla cartella `extrapoints` esegui `make -C simulator run`. `make` verifica la compilazione, `-C simulator` seleziona la cartella e `run` avvia la finestra. Premi Invio per partire, Spazio per saltare e P per la pausa. Con F puoi fermare l'orologio e con N avanzare di 10 ms, osservando `game.y` e `game.jump_tick`. I [comandi e una prova passo passo](simulator/README.md) sono nella cartella del simulatore.

**Prima lettura.** Parti dal salto qui sotto. Poi apri fianco a fianco [main.c](Dino/Source/main.c) e [game.c](Dino/Source/game.c). Prova a individuare chi decide che sono passati 10 ms, chi decide se la mascotte può saltare e chi la sposta sullo schermo. Sono tre pezzi distinti del programma.

| Percorso | Cosa impari |
|---|---|
| [1. Un salto completo](#1-un-salto-completo) | Seguire un evento da KEY2 al display |
| [2. Dal reset alla prima schermata](#2-dal-reset-alla-prima-schermata) | Startup, clock, LCD, touch e diagnosi dello schermo nero |
| [3. Il tempo e gli ingressi](#3-il-tempo-e-gli-ingressi) | RIT, coda, tasti, joystick, potenziometro |
| [4. Le regole di gioco](#4-le-regole-di-gioco) | Stati, salto, casualità, collisioni, punteggio e bonus |
| [5. Grafica e suono](#5-grafica-e-suono) | Memoria, pixel, TIMER0 e DAC |
| [6. La fine della partita](#6-la-fine-della-partita) | Eccezione SVC, record e riavvio |
| [7. Laboratorio in Keil](#7-laboratorio-in-keil) | Prove guidate, risultati attesi e test Linux |
| [8. Come dichiarare il contributo AI](#8-come-dichiarare-il-contributo-ai) | Testo per il setup, video e autovalutazione |

## 1. Un salto completo

Immagina di aver già premuto INT0. Vedi spuntare mezzo logo arancione dal terreno e premi KEY2. Dove si decide che la mascotte salirà di 40 pixel?

| Momento | File e funzione | Che cosa cambia |
|---|---|---|
| Premi KEY2 | [IRQ_button.c](Dino/Source/button_EXINT/IRQ_button.c) · `EINT2_IRQHandler` | Il pin P2.12 passa da 1 a 0. L'interrupt registra `down[2] = 1`. Il personaggio è ancora a terra. |
| Il RIT legge il tasto due volte premuto | [lib_button.c](Dino/Source/button_EXINT/lib_button.c) · `read_buttons` | Il contatore passa da 1 a 2 e poi a 3. Solo sul passaggio a 3 compare il bit `KEY2_PRESS`. |
| Arriva il campione | [IRQ_RIT.c](Dino/Source/RIT/IRQ_RIT.c) · `RIT_IRQHandler` | Il campione contenente quel bit viene salvato in una coda. |
| Il programma lo elabora | [main.c](Dino/Source/main.c) · `next_input` e `game_tick` | Il main preleva il campione e lo passa alle regole di gioco. |
| Inizia il salto | [game.c](Dino/Source/game.c) · `jump` e `move_runner` | `jumps` diventa 1, `jump_start` vale 0. Già al primo aggiornamento `jump_tick = 1` e `y = 1`. |
| Senti e vedi il salto | [IRQ_timer.c](Dino/Source/timer/IRQ_timer.c) e [display.c](Dino/Source/display.c) | Parte un tono. Al prossimo disegno il corpo viene posizionato in base alla quota raggiunta. |

Se tieni KEY2 premuto, il contatore rimane a 3. Per il secondo salto devi rilasciare e premere ancora. **I 40 pixel dipendono dalla formula in `move_runner`.** Il tasto produce un evento, il RIT scandisce il tempo e il display rappresenta il risultato.

```text
INT0, KEY1, KEY2 → EINT → down[] ─────┐
Joystick → GPIO1 ─────────────────────┼→ RIT ogni 10 ms → coda di Input
Potenziometro → ADC → adc_value ──────┘                       ↓
Touch → SSP1 → read_touch() ────────────────────────────→ main()
                                                             ↓
                                                       game_tick()
                                                   ↙         ↓       ↘
                                             stato Game    suono     LOSE
                                                 ↓           ↓         ↓
                                            draw_screen   TIMER0     svc 0
                                                 ↓           ↓         ↓
                                                LCD         DAC      READY
```

Il programma gira sul Cortex-M3. In Keil con `SW_DEBUG` l'emulatore riproduce le periferiche. Sulla scheda fisica lo stesso sorgente accede ai registri reali. Su Linux i test chiamano direttamente alcune funzioni C. È per questo che possiamo studiare un salto anche quando la calibrazione blocca l'avvio in Keil.

![Schermata READY ricostruita dal codice grafico](anteprime/ready.png)

Le sei immagini sono fotogrammi di prova. Il programma [display_test.c](tests/display_test.c) imposta situazioni di gioco sul PC e usa lo stesso codice di disegno di Claude Run. Al posto del pannello fisico scrive in una matrice di pixel su Linux. La grafica in Keil e sulla LandTiger resta da verificare.

## 2. Dal reset alla prima schermata

### Il progetto e i file di supporto

| File | Che cosa cercare |
|---|---|
| [Dino.uvprojx](Dino/Dino.uvprojx) | Definisce i due target, i file compilati, i percorsi degli header, il dispositivo e la macro `SIMULATOR` per `SW_DEBUG`. Il simulatore usa `-pLPC1768` per il microcontrollore e `-dLandTiger` per il modello della scheda. |
| [Dino.uvoptx](Dino/Dino.uvoptx) | Conserva opzioni della sessione di debug, inclusa la selezione del simulatore per il target software. Il file `.uvguix` riguarda l'interfaccia locale di µVision. |
| [startup_LPC17xx.s](Dino/Source/startup_LPC17xx.s) | Contiene lo stack iniziale, la tabella dei vettori e gli handler predefiniti. Alle righe 121–125, `Reset_Handler` carica l'indirizzo di `__main` in R0 e ci salta con `BX R0`. |
| [system_LPC17xx.c](Dino/Source/system_LPC17xx.c) | Configura oscillatore, PLL, clock delle periferiche e memoria Flash. Contiene la misura usata dall'emulatore per scalare il tempo. |
| [game.h](Dino/Source/game.h) | Vocabolario comune. Dimensioni, stati, eventi, strutture e firme delle funzioni di gioco. |
| [board.h](Dino/Source/board.h) | Interfaccia fra programma e periferiche. Dichiara `adc_value`, `read_buttons`, `next_input`, `sound_init` e `play_sound`. |

`__main` è il punto di ingresso del runtime C. Prepara la memoria delle variabili inizializzate e di quelle da azzerare, poi raggiunge il nostro `main`. Qui `SystemInit()` viene chiamata esplicitamente in [main.c, riga 41](Dino/Source/main.c#L41).

**Come leggere gli header.** In `game.h`, `extern Game game` permette a più file di riferirsi alla stessa variabile. Lo spazio è definito una sola volta da `Game game` in `game.c`. Una variabile `static` a livello di file, come `seed`, è invece interna a quel file. Una `static` locale, come `held` in `read_touch`, conserva il valore tra chiamate.

Gli header [CMSIS_core](Dino/Source/CMSIS_core/) danno nomi C alle funzioni del processore. `core_cm3.h` espone il controller degli interrupt NVIC, `cmsis_compiler.h` seleziona il supporto per il compilatore e `cmsis_armclang.h` fornisce operazioni come `__WFI()`. `cmsis_version.h` contiene le versioni e `mpu_armv7.h` supporta la protezione della memoria. Il gioco non configura regioni MPU proprie. Il pack LPC1700_DFP fornisce `LPC17xx.h` e `system_LPC17xx.h`. Il primo definisce, per esempio, a quali indirizzi corrispondono i registri di `LPC_GPIO2`.

### Clock e ordine di avvio

Il quarzo è a 12 MHz. I valori di [system_LPC17xx.c, righe 283–291](Dino/Source/system_LPC17xx.c#L283) danno M = 100, N = 6 e divisore 4. Il clock del core è 12 MHz × 2 × 100 / 6 / 4 = **100 MHz**. TIMER0 usa 25 MHz. La libreria RIT seleziona esplicitamente 100 MHz.

Con `SIMULATOR`, `ScaleFlag` passa a 1 durante 100.000 istruzioni `NOP` e poi a 0. L'emulatore usa questo intervallo per la misura. Lascia correre `SystemInit` con F5, perché fermarti nel ciclo altera il tempo misurato.

Leggi [main.c, righe 41–58](Dino/Source/main.c#L41) in ordine.

1. `SystemInit` prepara i clock. `LCD_Initialization` prepara il display. `TP_Init` prepara il pannello touch.
2. `TouchPanel_Calibrate` aspetta tre tocchi. Se `matrix.Divider == 0` il ciclo riparte.
3. `reset_game` prepara READY e `draw_screen` disegna la prima schermata.
4. `PINSEL3` seleziona la funzione GPIO per P1.25–29. `FIODIR` li mette in ingresso. Partono poi la configurazione dei pulsanti, la prima conversione ADC e la preparazione del DAC.
5. Il main assegna la priorità al RIT, lo configura e lo abilita. Solo adesso la coda inizia a ricevere campioni.

**Conseguenza pratica.** Se il programma è fermo nella calibrazione, INT0 non può avviare il gioco. A quel punto non è ancora stata eseguita neppure `BUTTON_init()`.

### LCD e touch sono due periferiche distinte

[GLCD.h](Dino/Source/GLCD/GLCD.h) definisce i pin di controllo, i colori e `DISP_ORIENTATION = 90`. [GLCD.c](Dino/Source/GLCD/GLCD.c) invia comandi e dati all'LCD. `LCD_Send` usa P2.0–7 due volte per trasferire una parola da 16 bit. `LCD_SetCursor` trasforma il punto logico (x, y) in (y, 319 − x). Per questo possiamo ragionare su uno schermo orizzontale 320 × 240.

[TouchPanel.h](Dino/Source/TouchPanel/TouchPanel.h) definisce una coppia di coordinate, la matrice di calibrazione e `TP_INT_IN`. Il bit P2.13 vale **0 quando tocchi**. [TouchPanel.c](Dino/Source/TouchPanel/TouchPanel.c) usa la porta seriale SSP1 per leggere il controller del pannello. P0.6 seleziona il dispositivo e P0.7–9 portano clock e dati.

Il touch restituisce due misure grezze. Per ottenere i pixel si usano tre coppie di punti.

| Croce | Punto LCD già noto, `DisplaySample` | Misura da raccogliere |
|---|---|---|
| 1 | (45, 45), alto a sinistra | `ScreenSample[0]` |
| 2 | (45, 195), basso a sinistra | `ScreenSample[1]` |
| 3 | (275, 120), a destra | `ScreenSample[2]` |

1. [DrawCross](Dino/Source/TouchPanel/TouchPanel.c#L264) disegna il bersaglio. [Read_Ads7846](Dino/Source/TouchPanel/TouchPanel.c#L321) prova a raccogliere nove coppie. Per ogni asse calcola tre medie di tre misure, confronta le medie e usa le due più vicine. Un tocco troppo breve o instabile può restituire un puntatore nullo.
2. Il programma salva il punto, cancella la croce e aspetta il rilascio. Senza questa attesa il dito fermo potrebbe fornire due punti identici.
3. [setCalibrationMatrix](Dino/Source/TouchPanel/TouchPanel.c#L395) trova una trasformazione affine. Per esempio, `xLCD = (An × xGrezzo + Bn × yGrezzo + Cn) / Divider`. Per Y usa `Dn`, `En`, `Fn`. Servono tre punti perché ogni asse ha tre coefficienti da determinare. Tre punti allineati non bastano e producono un divisore nullo.
4. Durante il gioco [getDisplayPoint](Dino/Source/TouchPanel/TouchPanel.c#L436) applica la trasformazione a ogni tocco accettato. Un divisore diverso da zero permette il calcolo, ma non garantisce di aver toccato il centro corretto delle croci.

### Se lo schermo resta nero

Avvia il debug di Dino in `SW_DEBUG`. Con F9 metti un breakpoint alla volta e con F5 lascia eseguire il codice. Se il compilatore ha spostato un'istruzione, usa la prima riga eseguibile vicina o la finestra Disassembly.

| Dove fermarti | Cosa puoi concludere |
|---|---|
| [GLCD.c, riga 306](Dino/Source/GLCD/GLCD.c#L306), dopo la lettura di `DeviceCode` | La sequenza specifica di inizializzazione è eseguita per `0x9325` o `0x9328`. Se il valore è disponibile, annotalo. Un altro ID fa saltare quel blocco. |
| [TouchPanel.c, riga 495](Dino/Source/TouchPanel/TouchPanel.c#L495) | Sono già stati inviati i comandi per fondo nero, testo e croce. Se non vedi nulla, indaga la visualizzazione LCD. Il solo raggiungimento della riga non prova che i pixel siano comparsi. |
| [TouchPanel.c, righe 498–500](Dino/Source/TouchPanel/TouchPanel.c#L498) | È stato ottenuto un campione valido. Dopo l'assegnazione controlla `ScreenSample`. Se resti nel ciclo di rilascio, guarda il bit 13 di GPIO2. |
| [main.c, riga 48](Dino/Source/main.c#L48) | La calibrazione è terminata con divisore diverso da zero. Supera `reset_game` e verifica `game.time == 1000`. |

Anche il template originale ha mostrato lo schermo nero sotto Wine. Questo rende plausibile un problema comune di ambiente o driver. La causa resta aperta. Su Windows prova prima il template con `SW_DEBUG` e poi Dino con le stesse impostazioni. Sulla scheda usa `LandTiger_LPC1768 (release)`.

Il progetto separato [test](test/Source/main.c) ha `calibration_step`, `waiting_release` e l'esito verde o rosso. Questi indicatori esistono solo lì. In Dino la calibrazione passa direttamente a READY. Inoltre in Dino i prodotti intermedi di `Cn` e `Fn` possono superare il limite degli interi a 32 bit prima dell'assegnazione a `long double`. La correzione è presente solo in [test/TouchPanel.c](test/Source/TouchPanel/TouchPanel.c). Questo rischio riguarda il calcolo **dopo** i tre tocchi e non spiega una prima croce invisibile.

## 3. Il tempo e gli ingressi

### Chi fa avanzare il gioco

Il Repetitive Interrupt Timer genera un interrupt periodico. [RIT.h](Dino/Source/RIT/RIT.h) dichiara le funzioni. [lib_RIT.c](Dino/Source/RIT/lib_RIT.c#L58) seleziona il clock del core in `PCLKSEL1`, alimenta il RIT tramite `PCONP`, scrive la soglia in `RICOMPVAL` e configura l'azzeramento automatico al confronto. `NVIC_EnableIRQ` autorizza l'interrupt nel processore. `enable_RIT` avvia il conteggio impostando il bit 3 di `RICTRL`.

Perché il main passa `0x000F4240`?

- 100 MHz equivalgono a 100.000.000 cicli al secondo.
- 10 ms sono 10 / 1000 di secondo.
- 100.000.000 × 10 / 1000 = 1.000.000 cicli, cioè `0x000F4240`.
- Un **tick** corrisponde a 10 ms. `SECOND = 100` e `game.time = 1000` corrispondono rispettivamente a un secondo e a dieci secondi.

[IRQ_RIT.c, righe 35–44](Dino/Source/RIT/IRQ_RIT.c#L35) contiene il produttore della coda. `RIT_IRQHandler` riconosce l'interrupt scrivendo 1 nel flag di `RICTRL`. Legge pulsanti e joystick, copia l'ultimo ADC disponibile, incrementa `ticks` e avvia la conversione successiva. Qui non si disegna nulla. Se il disegno fosse lento dentro l'interrupt, anche il campionamento successivo potrebbe risentirne.

### Come arriva un campione al main

[game.h](Dino/Source/game.h#L27) definisce `Input`. `keys` è una maschera di bit, `joy` e `touch` sono eventi, `adc` è un valore da 0 a 4095. Il RIT compila i campi relativi ai tasti, al joystick e all'ADC. Il main si occupa del touch.

| Variabile in [IRQ_RIT.c](Dino/Source/RIT/IRQ_RIT.c) | Significato |
|---|---|
| `ticks` | Quanti campioni ha prodotto il RIT |
| `done` | Quanti campioni ha già prelevato il main |
| `pending = ticks - done` | Quanti aggiornamenti restano da elaborare |
| `samples[128]` | Coda circolare. Dopo l'indice 127 si torna a 0 tramite il resto della divisione per 128. |

Immagina che il main stia disegnando. Al suo ritorno `ticks = 105` e `done = 100`. [next_input](Dino/Source/RIT/IRQ_RIT.c#L46) preleva il campione 100, porta `done` a 101 e restituisce vero. Il ciclo interno del main continua fino a esaurire i campioni. In PLAYING senza altri eventi, cinque campioni consumano 50 ms di gioco, anche se alla fine si disegna una sola immagine.

`volatile` segnala al compilatore che il dato può cambiare per effetto di altri contesti di esecuzione. La copia di un'intera struttura richiede più operazioni. Per evitare che il RIT la modifichi a metà lettura, `next_input` disabilita brevemente gli interrupt mascherabili, copia il dato e li riabilita. Disegno e logica avvengono fuori dalla sezione protetta.

**Limite.** 128 campioni coprono 1,28 s. Con 150 tick arretrati i primi 22 sono stati sovrascritti. Il programma avanza comunque di 150 tick. Nei 22 più vecchi annulla tasti e joystick per evitare pressioni duplicate. Il valore ADC originale di quei tick è perso e viene letto quello più recente che occupa la stessa cella. Se è il RIT stesso a perdere interrupt, la coda non può ricostruirli.

### Il ciclo infinito di [main.c, righe 60–77](Dino/Source/main.c#L60)

1. Se non c'è lavoro, `__WFI()` sospende il processore in attesa di un interrupt. Anche un interrupt audio può risvegliarlo. Il main ricontrolla sempre la coda.
2. Quando trova un campione legge il touch e lo aggiunge al primo `Input` della serie. La lettura avviene **una volta per gruppo**. Un tocco osservato ora non viene replicato per ogni tick arretrato.
3. Per ciascun campione chiama `game_tick(in)`. Se il risultato è `LOSE` esegue `svc 0`. Passa poi il risultato a `play_sound`.
4. Dopo almeno quattro campioni controlla se ridisegnare. 100 / 4 = **al massimo 25 fotogrammi al secondo**. È una frequenza massima teorica. La velocità effettiva del display va misurata.

### Pulsanti e rimbalzo

[button.h](Dino/Source/button_EXINT/button.h) dichiara `down[3]` e gli handler. [lib_button.c](Dino/Source/button_EXINT/lib_button.c) configura P2.10–12 come ingressi, seleziona la funzione EINT in `PINSEL4`, abilita i fronti in `EXTMODE` e sceglie quelli di discesa in `EXTPOLAR`. I tre pin sono attivi bassi. [IRQ_button.c](Dino/Source/button_EXINT/IRQ_button.c) associa ciascun interrupt alla funzione comune `pressed(i)`.

| Tasto | Pin | Indice | Bit in `keys` | Effetto |
|---|---|---|---|---|
| INT0 | P2.10 | 0 | `001` = 1 | Avvia da READY |
| KEY1 | P2.11 | 1 | `010` = 2 | Pausa o ripresa |
| KEY2 | P2.12 | 2 | `100` = 4 | Salto |

Un contatto meccanico può aprirsi e chiudersi più volte durante la stessa pressione. Al primo fronte `pressed` disabilita il relativo interrupt, riporta il pin alla funzione GPIO, pulisce il flag in `EXTINT` e mette `down[i] = 1`. Da lì il RIT legge il livello del pin.

| Lettura di KEY2 | `down[2]` dopo la lettura | Risultato |
|---|---|---|
| Primo fronte EINT2 | 1 | Inizio del controllo |
| Primo campione basso | 2 | Attesa |
| Secondo campione basso | 3 | Un evento `KEY2_PRESS` |
| Ancora basso | 3 | Nessun nuovo evento |
| Primo alto | 3 | Possibile rilascio |
| Secondo alto consecutivo | 0 | Ripristino della funzione EINT e riabilitazione |

Con un segnale stabile, due letture distano 10 ms. La prima può arrivare subito dopo il fronte oppure quasi 10 ms dopo. Il ritardo di riconoscimento tipico è quindi fra 10 e 20 ms. Il codice richiede due letture alte consecutive per riarmare il tasto. Un singolo alto intermedio non azzera subito `down`.

L'espressione `in.keys & KEY2_PRESS` controlla solo il bit di KEY2. Se arrivano insieme KEY1 e KEY2, `keys` vale 6 e i due bit sono entrambi veri. Cosa succede lo decide l'ordine degli `if` in `game_tick`.

### Joystick e orientamento

[read_joystick](Dino/Source/RIT/IRQ_RIT.c#L11) calcola `(~LPC_GPIO1->FIOPIN >> 25) & 31`. L'inversione rende attive a 1 le direzioni premute. Lo spostamento porta P1.25 nel bit 0. La maschera 31, cioè `11111` in binario, tiene cinque bit. La funzione aspetta due letture uguali, segnala una sola direzione e richiede il ritorno stabile a riposo prima della successiva. Una combinazione di più bit non è una direzione valida.

| Comando sul gioco orizzontale | Pin | Valore | Movimento se l'emulatore mostra la scheda verticale |
|---|---|---|---|
| CENTER | P1.25 | 1 | Premi al centro |
| LEFT | P1.26 | 2 | Giù |
| UP | P1.27 | 4 | Sinistra |
| DOWN | P1.28 | 8 | Destra |
| RIGHT | P1.29 | 16 | Su |

Sulla LandTiger ruotata di 90° in senso orario segui direttamente la direzione scritta. I tasti fisici si trovano a sinistra, dall'alto KEY1, KEY2, INT0 e RESET.

### Potenziometro e velocità

[adc.h](Dino/Source/adc/adc.h) dichiara le routine. [lib_adc.c](Dino/Source/adc/lib_adc.c) collega P1.31 al canale AD0.5. Il divisore impostato a 4 divide per 5 e porta il clock dell'ADC a 25 / 5 = 5 MHz. `ADC_start_conversion` avvia la misura. Alla fine della conversione [IRQ_adc.c](Dino/Source/adc/IRQ_adc.c) estrae i bit 15–4 di `ADGDR` tramite `(ADGDR >> 4) & 0xFFF`. Dodici bit consentono 4096 valori.

In [game.c, righe 167–170](Dino/Source/game.c#L167) la velocità in pixel al secondo è `100 + (adc × 80) / 4095`. Vale 100 a fondo scala minimo, 140 con ADC = 2048 e 180 al massimo. Al tick successivo con il nuovo campione cambia lo spostamento. Il countdown resta identico.

**Perché serve `fraction`?** A 180 px/s occorrono 1,8 pixel ogni 10 ms. Se dividessimo ogni volta 180 per 100 con gli interi otterremmo sempre 1. Il codice conserva i centesimi di pixel avanzati.

| Tick | Somma prima della divisione | `dx` in pixel | Resto `fraction` |
|---|---|---|---|
| 1 | 180 | 1 | 80 |
| 2 | 260 | 2 | 60 |
| 3 | 240 | 2 | 40 |
| 4 | 220 | 2 | 20 |
| 5 | 200 | 2 | 0 |

In 50 ms lo sfondo ha percorso 9 pixel. In un secondo ne percorre 180. La variabile `game.distance` serve per lo scorrimento e l'animazione delle zampe. I punti dipendono dagli ostacoli.

## 4. Le regole di gioco

### Come leggere [game.h](Dino/Source/game.h) e [game.c](Dino/Source/game.c)

`Input` descrive cosa è arrivato in un tick. `Obstacle` contiene tipo, posizione orizzontale, larghezza, quota del bordo superiore e indicatore del premio già assegnato. `Game` conserva ciò che serve per calcolare il tick seguente.

| Campi di `game` | Domanda a cui rispondono |
|---|---|
| `state`, `stats` | Sto giocando? È aperta la schermata delle statistiche? |
| `score`, `multiplier`, `time` | Quanto ho guadagnato, quanto vale il prossimo ostacolo e quanti tick restano? |
| `jumps`, `y`, `jump_start`, `jump_tick` | Quanti salti ho usato, a quale quota sono, da dove e da quanto tempo sto saltando? |
| `distance`, `fraction`, `next_obstacle`, `obstacle[2]` | Quanto è scorso il terreno, quanto avanza e quanti pixel mancano alla prossima generazione? |
| `next_bonus`, `bonus_time`, `direction` | Quanti tick mancano alla prossima richiesta o alla sua scadenza? Quale direzione è attesa? |

[reset_game](Dino/Source/game.c#L14) assegna `(Game){0}` all'intera struttura. Poi imposta READY, moltiplicatore 1 e 1000 tick. Nello stato READY il tempo resta fermo. Il tick che riceve INT0 passa a PLAYING e restituisce `START`. Il movimento e il countdown iniziano con il tick seguente.

```text
READY ── INT0 ──→ PLAYING ── KEY1 ──→ PAUSED
  ↑                  ↑                   │
  │                  └────── KEY1 ───────┘
  └── SVC ←── LOSE ←── collisione o tempo esaurito in PLAYING
```

[game_tick](Dino/Source/game.c#L125) controlla prima Stats, poi la pausa, poi il touch e READY. Un `return` chiude l'elaborazione del tick. Questa scelta spiega più comportamenti contemporaneamente.

- KEY1 insieme a KEY2 durante PLAYING attiva la pausa. Il salto viene ignorato. Durante PAUSED il main continua a consumare gli ingressi, quindi non si accumulano salti da eseguire alla ripresa.
- Stats è un flag sovrapposto a READY o PLAYING. Finché resta aperto, un nuovo tocco lo chiude e quel tick termina. La partita riprende dallo stato che aveva.
- Add Time funziona anche in READY. Aggiunge 1000 tick a `game.time` e 10 **secondi** ad `added`. In PLAYING nello stesso aggiornamento si consuma un tick, quindi passando da 350 si arriva a 1349. L'incremento rispetto alla partita senza tocco è esattamente 1000.
- Nel normale tick di gioco si scala il tempo, si elabora il salto, si aggiorna la distanza, si valuta il bonus e infine si muovono gli ostacoli. Se il tempo arriva a zero si esce subito con `LOSE`.

### Un tocco equivale a un evento

[read_touch](Dino/Source/main.c#L13) usa `held` per ricordare un contatto già letto. Servono due letture di rilascio per riarmarlo. La frequenza dipende dal main, quindi due letture non corrispondono necessariamente a 20 ms. Dopo la conversione in pixel, il programma scarta i punti oltre lo schermo.

| Punto toccato | Risultato |
|---|---|
| Stats aperto, qualunque punto valido | `CLOSE` |
| y < 192 durante la partita | `NO_TOUCH` |
| y ≥ 192 e x < 160 | `ADD_TIME` |
| y ≥ 192 e x ≥ 160 | `STATS` |

### Salto e doppio salto

[jump](Dino/Source/game.c#L27) salva la quota attuale in `jump_start`, incrementa `jumps` e azzera il tempo locale del salto. [move_runner](Dino/Source/game.c#L34) usa una parabola. La coordinata `game.y` misura l'altezza dei piedi rispetto al terreno, quindi cresce quando il personaggio sale.

**Quota = quota iniziale + t × (80 − t) / 40**, con t in tick dall'ultima pressione accettata.

| t | Tempo | Quota partendo da terra |
|---|---|---|
| 0 | 0 ms | 0 px |
| 20 | 200 ms | 30 px |
| 40 | 400 ms | 40 px |
| 60 | 600 ms | 30 px |
| 80 | 800 ms | 0 px |

Il logo basso è alto 16 pixel e quello alto 44. La punta del triangolo oscilla tra 44 e 48 pixel. Il salto singolo raggiunge al massimo 40. Se premi di nuovo vicino al culmine, la seconda parabola parte dalla quota già raggiunta. Puoi arrivare a circa 80 pixel. Premendo due volte troppo presto potresti comunque urtare un ostacolo alto. Alla terza pressione `game.jumps < 2` è falso. Quando la quota scende a zero o sotto, il codice azzera quota e numero di salti.

### Ostacoli e generazione pseudocasuale

[random_value](Dino/Source/game.c#L9) usa un LFSR a 16 bit. A ogni chiamata sposta `seed` di un bit a destra. Se il vecchio bit meno significativo era 1 applica uno XOR con `0xB400`. Partendo da `0xACE1`, il primo passo dà `0x5670 XOR 0xB400 = 0xE270`. A parità di stato la sequenza è ripetibile. Il codice la fa avanzare anche durante READY, così il momento in cui premi INT0 influenza la partita.

[spawn](Dino/Source/game.c#L47) cerca uno dei due posti liberi, identificato da `height == 0`. Sceglie il tipo con `random_value() % 3`, imposta x = 320 e azzera `passed`. Nello stesso tick, `move_obstacles` sottrae già `dx`. Il primo bordo può quindi trovarsi a 319 o 318. I **tre tipi** descrivono cosa si può generare, i **due posti** in `obstacle[2]` limitano quante istanze possono coesistere.

| Valore di `type` | Larghezza | Bordo superiore dal terreno | Bordo inferiore | Come passare |
|---|---:|---:|---:|---|
| 0 · `LOW_LOGO` | 32 px | 16 px | 0 px | KEY2 una volta |
| 1 · `HIGH_LOGO` | 44 px | 44 px | 0 px | KEY2, rilascio, secondo KEY2 vicino al culmine |
| 2 · `WARNING` | 32 px | 44, 46 o 48 px | 14, 16 o 18 px | Stesso doppio salto |

La costante `lowObstacIe` vale 16. Il nome segue la grafia della traccia, con una I maiuscola dopo la c. Il terzo ostacolo riprende il giallo degli avvisi di Claude. La variabile `height` misura sempre la **quota della cima**, anche quando l'ostacolo è in aria. Il triangolo misura 30 pixel in verticale, quindi il suo bordo inferiore sta a `height − WARNING_H`.

![Logo basso con la mascotte in corsa](anteprime/low.png)

![Logo alto durante la salita del primo salto](anteprime/high.png)

La sequenza `flight[] = {44, 46, 48, 46}` viene indicizzata da `(game.distance / 20) % 4`. La divisione intera cambia fase ogni 20 pixel percorsi. Il resto della divisione per 4 fa ricominciare il ciclo dopo 80 pixel. Poiché la distanza si ferma in pausa e nelle statistiche, anche il triangolo resta sospeso alla stessa quota.

`next_obstacle = 270 + random_value() % 80` imposta una soglia tra 270 e 349 pixel. Ogni tick si sottrae `dx`. A velocità massima il minimo nominale tra due generazioni è 270 / 180 = 1,5 s. Il doppio salto dell'esempio seguente dura 1,33 s. La soglia è spaziale, quindi cambiando velocità cambia anche l'intervallo in secondi. Il bonus può allungarlo ulteriormente.

### Come si decide la collisione

[move_obstacles](Dino/Source/game.c#L63) confronta due rettangoli. La mascotte è larga 40 pixel comprese le zampe laterali. Per le collisioni si usano i 24 pixel centrali, da `RUNNER_LEFT = 40` incluso a `RUNNER_RIGHT = 64` escluso. Il rettangolo dell'ostacolo va da `o->x` a `o->x + o->width` escluso. Conta anche lo spazio fra i raggi del logo o ai lati della punta del triangolo. Questa approssimazione evita un confronto fra singoli pixel.

```c
if (o->x < RUNNER_RIGHT && o->x + o->width > RUNNER_LEFT &&
    game.y < o->height && game.y + RUNNER_H > bottom)
    return LOSE;
```

1. Il bordo sinistro dell'ostacolo ha superato il bordo destro della mascotte? A x = 64 si toccano appena. A x = 63 inizia l'incrocio.
2. Il bordo destro dell'ostacolo è ancora oltre x = 40? Se sì, c'è sovrapposizione orizzontale.
3. I piedi della mascotte sono più bassi della cima dell'ostacolo? Se sono esattamente alla stessa quota si passa.
4. La testa della mascotte è sopra il bordo inferiore dell'ostacolo? A terra la testa arriva a 28 pixel. Sotto il triangolo ci sono al massimo 18 pixel liberi, quindi non ci si può infilare. E anche nel punto più basso la punta è a 44, oltre i 40 del salto singolo.

Quando `o->x + o->width <= 40`, la mascotte ha superato tutto l'ostacolo. Si assegnano `10 × multiplier` punti e si imposta `passed = 1`. Senza il flag si continuerebbe a guadagnare a ogni tick finché l'ostacolo è visibile. Quando `o->x + o->width <= 0` si libera il posto azzerando `height`.

### Tre salti eseguiti con il codice C

I valori provengono da `game_tick` su Linux nelle condizioni di [test_jump](tests/game_test.c). ADC = 0, velocità 100 px/s, moltiplicatore ×3, generazione successiva rinviata. Ogni tick l'ostacolo si sposta di un pixel. Partiamo con il logo basso a x = 76 e gli altri due a x = 106, in tre partite distinte. La prima pressione viene elaborata al tick 1 e la seconda, quando serve, al tick 37. Le righe mostrano lo stato **dopo** il tick.

| Ostacolo | Tick | x | Quota piedi | Punti | Cosa osservare |
|---|---:|---:|---:|---:|---|
| Logo basso | 1 | 75 | 1 | 0 | KEY2 |
| Logo basso | 13 | 63 | 21 | 0 | Primo incrocio, 21 ≥ 16 |
| Logo basso | 40 | 36 | 40 | 0 | Culmine |
| Logo basso | 68 | 8 | 20 | 30 | 8 + 32 = 40, premio |
| Logo basso | 80 | −4 | 0 | 30 | Atterraggio |
| Logo alto | 36 | 70 | 39 | 0 | Quasi al culmine del primo salto |
| Logo alto | 37 | 69 | 40 | 0 | Secondo KEY2, quota iniziale 39 |
| Logo alto | 43 | 63 | 51 | 0 | Primo incrocio, 51 ≥ 44 |
| Logo alto | 76 | 30 | 79 | 0 | Culmine del secondo salto |
| Logo alto | 110 | −4 | 50 | 30 | −4 + 44 = 40, premio |
| Logo alto | 133 | −27 | 0 | 30 | Atterraggio |
| Triangolo | 43 | 63 | 51 | 0 | La punta è a 48, si passa di 3 pixel |
| Triangolo | 98 | 8 | 66 | 30 | Superato 12 tick prima del logo alto perché più stretto |

**Prova a prevedere il risultato.** Togli il secondo KEY2 contro il triangolo. Al tick 43 la quota è 43 × 37 / 40 = 39 con la divisione intera. La punta si trova a 48 e la mascotte è già sopra il bordo inferiore. Le quattro condizioni sono vere e il risultato è `LOSE`. Gli anticipi in tabella sono esempi per un valore preciso del potenziometro. Il tempo della pressione fisica include anche l'antirimbalzo.

### Bonus del joystick

[update_bonus](Dino/Source/game.c#L97) usa due contatori. `next_bonus` scende mentre aspetti la richiesta, `bonus_time` scende mentre puoi rispondere. Il primo bonus arriva dopo 400–600 tick, cioè 4–6 s. I successivi arrivano 4–8 s dopo la chiusura del precedente. La scelta `UP + random_value() % 5` seleziona una delle cinque direzioni.

| Entro 500 tick | Effetto sul moltiplicatore |
|---|---|
| Risposta corretta | Aumenta di 1 fino a ×3 |
| Risposta errata | Torna a ×1 |
| Tempo scaduto senza risposta | Resta invariato |

Mentre `game.direction` è diversa da `NONE`, `move_obstacles` continua a spostare gli ostacoli esistenti e blocca `spawn`. Se rispondi correttamente nello stesso tick in cui oltrepassi un logo basso, il programma applica il nuovo moltiplicatore perché valuta prima il bonus.

![Partita con richiesta LEFT, moltiplicatore doppio e avviso giallo](anteprime/play.png)

## 5. Grafica e suono

### Come si disegna Claude Run

Apri [display.c](Dino/Source/display.c) accanto all'immagine di READY. Il disegno nasce da rettangoli, righe e caratteri. Tutte le coordinate sono espresse in pixel del display 320 × 240. I colori sono costanti RGB565, con 5 bit per il rosso, 6 per il verde e 5 per il blu. `PAPER` è il fondo crema, `INK` il quasi nero, `ORANGE` l'arancione della mascotte e dei loghi, `GOLD` il giallo del triangolo e `CLOUD` il grigio delle nuvole.

| Coordinate verticali | Cosa vedi | Funzioni in `display.c` |
|---|---|---|
| 0–38 | Punteggio, moltiplicatore, tempo e record | `controls`, `number` e `draw_screen` |
| 39–59 | Comandi, pausa o direzione e tempo del bonus | `message` |
| 60–175 | Titolo in READY, nuvole, mascotte e ostacoli | `title` e `scenery` |
| 176–191 | Linea del terreno e sassolini | `controls` e `scenery` |
| 192–239 | Add Time e Stats | `frame` e `label` |

[box](Dino/Source/display.c#L12) disegna un rettangolo con una chiamata a `LCD_DrawLine` per ogni riga. Taglia i bordi orizzontali prima di passare le coordinate al driver. Se un logo largo 44 ha x = −4, sul display rimangono i 40 pixel da 0 a 39. La larghezza restante coincide con quella usata dalla logica. `frame` combina quattro rettangoli sottili per il bordo dei pulsanti.

[label](Dino/Source/display.c#L32) passa il testo a `GUI_Text`. `number` converte un intero in cifre, eventualmente aggiunge «s» e centra il testo sottraendo metà della larghezza. Un carattere misura 8 × 16 pixel. [AsciiLib.c](Dino/Source/GLCD/AsciiLib.c) e [AsciiLib.h](Dino/Source/GLCD/AsciiLib.h) forniscono i caratteri del template. [title](Dino/Source/display.c#L48) legge i singoli bit dei caratteri di CLAUDE RUN e disegna blocchi da 2 × 2, ottenendo lettere grandi il doppio. [HzLib.c](Dino/Source/GLCD/HzLib.c) e [HzLib.h](Dino/Source/GLCD/HzLib.h) sono il supporto ai caratteri GBK del template. Il gioco usa solo ASCII.

### Zampe, sguardo e battito delle palpebre

[mascot](Dino/Source/display.c#L62) parte da `RUNNER_X = 32`. Disegna un rettangolo per la testa e il corpo, una fascia larga 40 pixel per le braccia e due coppie di zampe. L'autore ha fornito l'immagine di riferimento. La sagoma è stata ricostruita con primitive C per poter spostare gli occhi e le zampe separatamente.

```c
int x = RUNNER_X, y = FLOOR - RUNNER_H - g->y;
int step = (g->distance / 12) & 1;
int blink = g->state != READY && !g->jumps && g->time % 250 < 12;
```

- **Quota.** La coordinata dello schermo cresce verso il basso. La testa inizia a 176 − 28 = 148 a terra e a 108 al culmine del primo salto. La logica considera sempre l'intero rettangolo di collisione anche quando le zampe si accorciano.
- **Corsa.** Ogni 12 pixel il quoziente cambia. `& 1` ne tiene solo la parità. `step` alterna così 0 e 1. La coppia di zampe corrispondente passa da 6 a 3 pixel. In READY la distanza è zero e le quattro zampe sono distese.
- **Occhi.** In corsa il rettangolo nero dell'occhio è alto 6 pixel. Quando il resto del tempo diviso per 250 è da 0 a 11, si riduce a una riga. A terra è un battito di circa 120 ms ogni 2,5 s di gioco. Il countdown si ferma in pausa. Aggiungere 1000 tick lascia invariata la fase perché 1000 è multiplo di 250.
- **Salto.** Con `jumps` diverso da zero, entrambe le coppie di zampe si sollevano e gli occhi salgono da `y + 5` a `y + 2`. Così la mascotte guarda in alto senza che l'animazione alteri la parabola.

### Come si disegnano i tre ostacoli

[logo](Dino/Source/display.c#L81) usa due piccole sagome testuali basate sull'immagine del logo fornita dall’autore. Ogni `#` accende un quadrato arancione di 2 × 2 pixel. Il punto lascia visibile il fondo. Il logo basso ha 16 colonne e 8 righe, quello alto 22 colonne e 22 righe. Ecco il ciclo che legge una riga alla volta.

```c
int x, y;
for (y = 0; y < o->height / 2; y++) {
    const char *row = o->type == LOW_LOGO ? small[y] : large[y];
    for (x = 0; row[x]; x++)
        if (row[x] == '#')
            box(o->x + 2 * x, FLOOR - o->height + 2 * y, 2, 2, color);
}
```

Il progetto Keil compila in C90. Dichiara gli indici prima dei cicli, come in questo esempio. La forma `for (int x = …)` è stata introdotta in C99. In `scenery` una sola dichiarazione di `x` serve sia al ciclo delle nuvole sia a quello dei sassolini.

Per il logo basso la prima riga è a 176 − 16 = 160. L'ultima inizia a 174 e termina a 175, subito sopra il terreno. Per quello alto la prima riga è a 132. Se cambi una sagoma, aggiorna anche le dimensioni in `spawn` e le prove, perché il ciclo usa `height` per determinare quante righe leggere.

[warning](Dino/Source/display.c#L105) costruisce il triangolo a partire dalla punta. Le 15 fasce sono alte due pixel e vanno da 4 a 32 pixel di larghezza. Un secondo rettangolo giallo più stretto lascia un bordo scuro. Due rettangoli scuri formano il punto esclamativo. Con `height = 48` la punta è alla riga 128, il fondo arriva alla 157 e restano 18 righe libere prima del terreno. La quota arriva da `game.c`, così il movimento disegnato e quello usato per le collisioni sono sincronizzati.

### Come si aggiorna lo schermo senza due fotogrammi in RAM

[scenery](Dino/Source/display.c#L119) usa la distanza per spostare nuvole e sassolini alla stessa velocità degli ostacoli. Quando una nuvola esce a sinistra ne entra un'altra da destra. La linea tratteggiata del terreno rimane fissa. Il fondale è privo di parallasse.

[draw_screen](Dino/Source/display.c#L186) conserva `static Game last`, la copia dello stato usato nell'ultimo disegno. Supponi che il logo si sia spostato da x = 140 a x = 136.

1. `scenery(&last, 1)` ridisegna sul vecchio stato i soli elementi mobili con il colore crema. Il logo in x = 140 sparisce.
2. `scenery(&game, 0)` disegna prima le nuvole, poi gli ostacoli e infine la mascotte. Il logo riappare in x = 136. Se una parte della nuvola era coperta, viene ricostruita.
3. `last = game` conserva la situazione per il prossimo disegno. La barra superiore viene aggiornata quando cambiano i valori mostrati. Il messaggio cambia anche quando si entra in pausa o arriva il bonus.
4. Al primo avvio, all'apertura e alla chiusura di Stats si pulisce tutto il display. Alla partenza si cancella anche il titolo. La pausa conserva la posizione di tutti gli oggetti.

La versione precedente confrontava due matrici da 160 × 66 byte. Togliendole si eliminano **21.120 byte di matrici**. Rimane il costo delle scritture sul display per cancellare e ridisegnare gli oggetti mobili. Sulla scheda controlla fluidità e sfarfallio, in particolare quando il logo grande attraversa la scena.

**Perché leggi ancora 10 s quando `game.time` vale 999?** Il display usa `(game.time + 99) / SECOND`, arrotondando in alto. A 901 tick mostra 10 s, a 900 mostra 9 s. Allo zero il gioco passa alla SVC, quindi può tornare direttamente a 10 s senza mostrare una schermata a zero.

![Pausa durante un salto sopra l'avviso giallo](anteprime/pause.png)

![Statistiche di esempio dopo una partita con 50 punti e 10 secondi aggiunti](anteprime/stats.png)

### Come nasce un suono

Il potenziometro usa l'ADC per trasformare una tensione in un numero. Lo speaker fa il percorso inverso. Il DAC trasforma una successione di numeri in una tensione variabile su P0.26.

[timer.h](Dino/Source/timer/timer.h) dichiara le funzioni. [lib_timer.c](Dino/Source/timer/lib_timer.c) prepara TIMER0. `MCR = 3` abilita sia l'interrupt sia il reset del contatore quando questo raggiunge `MR0`. Il supporto per TIMER1 viene dal template e il gioco non lo avvia.

[IRQ_timer.c](Dino/Source/timer/IRQ_timer.c) contiene tre passaggi.

1. `sound_init` configura l'uscita DAC, prepara un valore di riposo e imposta la priorità di TIMER0. La tabella `sine` contiene 45 campioni per un periodo della sinusoide.
2. `play_sound` associa all'evento frequenza e durata. Azzera il timer, cancella gli interrupt pendenti, calcola quanti periodi riprodurre e avvia TIMER0. `QUIET` lascia finire l'effetto già in corso. Un nuovo effetto lo sostituisce.
3. `TIMER0_IRQHandler` riconosce l'interrupt scrivendo 1 in `IR` e porta il campione nei bit 15–6 di `DACR` tramite `<< 6`. Ogni 45 campioni ricomincia da zero e scala `cycles`. A zero ferma il timer e ripristina il valore di riposo.

| Evento | START | JUMP | DOUBLE_JUMP | POINT | BONUS | ERROR_TONE | LOSE |
|---|---:|---:|---:|---:|---:|---:|---:|
| Frequenza in Hz | 392 | 523 | 659 | 784 | 880 | 196 | 131 |
| Durata richiesta in ms | 120 | 80 | 90 | 75 | 135 | 120 | 350 |

Per JUMP servono 45 × 523 = 23.535 campioni al secondo. Con il timer a 25 MHz, `MR0 = 25.000.000 / 23.535 = 1062` con divisione intera. Il numero di periodi è `523 × 80 / 1000 = 41`. Le durate sono approssimate perché si riproducono periodi interi.

Il RIT a 100 interrupt/s non sarebbe abbastanza rapido per produrre il tono. TIMER0 ha priorità numerica 1, gli EINT 2 e il RIT 3. Fra questi tre, con il raggruppamento ordinario delle priorità del progetto, TIMER0 ha precedenza. La qualità va ascoltata anche sulla LandTiger.

## 6. La fine della partita

La specifica 12 richiede una vera chiamata SVC. Entrambe le sconfitte restituiscono lo stesso evento al main.

| Condizione | Dove nasce `LOSE` |
|---|---|
| Il tempo passa da 1 a 0 | [game.c, righe 161–162](Dino/Source/game.c#L161) |
| Il personaggio urta l'ostacolo | [game.c, righe 83–85](Dino/Source/game.c#L83) |

In [main.c, righe 67–70](Dino/Source/main.c#L67) trovi il passaggio da C ad assembly.

```c
sound = game_tick(in);
if (sound == LOSE)
    __asm volatile ("svc 0" ::: "memory");
play_sound(sound);
```

1. Il main gira in **Thread mode**. `svc 0` provoca l'eccezione sincrona SVCall. Lo zero è il numero immediato del servizio. Qui c'è un solo servizio, quindi l'handler non deve distinguere tra richieste diverse.
2. Il Cortex-M3 salva automaticamente sullo stack R0–R3, R12, LR, PC e xPSR. Entra in **Handler mode** e trova la funzione usando la voce SVCall nella [tabella dei vettori](Dino/Source/startup_LPC17xx.s#L66).
3. Lo [startup, righe 155–158](Dino/Source/startup_LPC17xx.s#L155) offre una definizione debole, indicata da `[WEAK]`. Il linker sceglie la definizione C di [SVC_Handler](Dino/Source/game.c#L21). Il disassemblato di `main.c` compilato per Cortex-M3 contiene `svc #0`. Dopo il Rebuild in Keil puoi verificare nella mappa del linker che quella voce sia collegata a `game.o`.
4. L'handler confronta il punteggio con `best` **prima** di chiamare `reset_game`. Invertendo le due operazioni confronterebbe sempre zero. Il ritorno dall'eccezione ripristina il contesto e il main può riprodurre il suono della sconfitta.

Nel frammento assembly `volatile` chiede al compilatore di mantenere l'istruzione per il suo effetto. `"memory"` lo avverte che la memoria può essere cambiata durante l'esecuzione, per esempio dall'handler che modifica `game`.

| Variabile | Prima della sconfitta | Dopo la SVC |
|---|---|---|
| `game.score` | 70 | 0 |
| `best` | 50 | 70 |
| `added` | 20 s | 20 s |
| `game.state` | PLAYING | READY |
| `game.time` | 0 per timeout | 1000 tick |
| `game.multiplier` | 3 | 1 |

`best` e `added` sono esterni a `Game` e rimangono in RAM tra partite. Un reset fisico inizializza nuovamente la RAM del programma e azzera entrambi. Anche `seed` è esterno alla struttura, quindi la sequenza pseudocasuale prosegue fra partite. Non esiste uno stato GAME_OVER persistente. Dopo la SVC si può premere di nuovo INT0.

## 7. Laboratorio in Keil

### Prepara il debug

Apri [Dino.uvprojx](Dino/Dino.uvprojx), scegli **SW_DEBUG**, esegui Rebuild All e avvia il debug con Ctrl+F5. Apri la finestra della LandTiger, Watch 1, Registers e, per la SVC, Disassembly. Per i test delle singole periferiche affianca GPIO, RIT, ADC, TIMER0 o DAC secondo la prova. F5 esegue, F9 attiva o rimuove un breakpoint, F10 supera una chiamata e F11 entra nella funzione quando è disponibile il sorgente.

In Watch aggiungi poche variabili alla volta. Se una variabile locale è stata ottimizzata, scegli una globale equivalente o osserva il flusso in Disassembly. Togli i breakpoint dagli handler periodici appena hai visto il dato che ti interessa. Per cronometrare una partita togli tutti i breakpoint.

| Gruppo | Espressioni utili |
|---|---|
| Calibrazione | `ScreenSample`, `matrix.Divider`, `display.x`, `display.y` |
| Avvio e pausa | `game.state`, `game.time`, `game.stats`, `down[2]` |
| Salto e collisione | `game.jumps`, `game.jump_tick`, `game.y`, `game.obstacle[0]`, `game.obstacle[1]` (espandi `type`, `width`, `height` e `passed`) |
| Velocità e bonus | `adc_value`, `game.fraction`, `game.distance`, `game.direction`, `game.bonus_time` |
| Record | `game.score`, `game.multiplier`, `best`, `added` |

### Prove da eseguire in ordine

**A. Avvio e primi tick · specifica 1.** Se non vedi la croce, segui prima la diagnosi del capitolo 2. A calibrazione completata fermati subito dopo `reset_game()`. Cerca READY, 1000 tick, zero punti, moltiplicatore 1 e altezza zero in entrambi gli ostacoli. Premi INT0. Sul tick di avvio `game.time` resta 1000. Al tick successivo diventa 999 e viene creato il primo ostacolo.

**B. Un solo salto per pressione · specifiche 3, 4 e 9.** Premi KEY2 e tienilo premuto. Metti un breakpoint sulla riga `game.jumps++` di [game.c](Dino/Source/game.c#L28). Alla prima entrata il valore è ancora 0, dopo l'incremento è 1. Riprendi e verifica che la pressione mantenuta non generi un secondo ingresso. Rilascia, ripremi vicino al culmine e verifica `jump_start`. Durante il volo una terza pressione non deve raggiungere quella riga. Supera un logo basso e guarda `passed` passare a 1 insieme all'incremento del punteggio.

**B2. Tre ostacoli e animazione.** Osserva un logo intero e un triangolo. Prova prima un solo salto e poi due, rilasciando KEY2 fra le pressioni. Con il triangolo in scena verifica che `height` assuma solo 44, 46 e 48. Premi KEY1 mentre vola e controlla che restino fermi sia x sia la quota. Sul terreno osserva le zampe alternate e il battito degli occhi. Nel salto guarda la posizione degli occhi rispetto al corpo. Dopo la chiusura di Stats verifica che non rimangano pixel della schermata precedente.

**C. Velocità · specifica 5.** Prova i due estremi del potenziometro. Controlla se `adc_value` si avvicina a 0 e 4095. A parità di 100 tick attivi la distanza deve aumentare rispettivamente di circa 100 e 180 pixel. In entrambi i casi `game.time` deve diminuire di 100. Confronta i tempi reali anche sulla scheda, senza arresti del debugger.

**D. Bonus e pausa · specifiche 2 e 6.** Durante un bonus premi KEY1 e annota `game.time`, `game.bonus_time`, `game.y` e la x di un ostacolo. Prova KEY2, joystick e touch. Quei valori devono restare fermi. Rilascia i comandi e riprendi con KEY1. Prova separatamente una risposta giusta, una sbagliata e nessuna risposta per 5 s. Aggiungi tempo prima dell'ultima prova, altrimenti potrebbe scadere prima la partita.

**E. Touch · specifiche 7 e 8.** In READY mantieni premuto Add Time. `game.time` deve passare da 1000 a 2000 una sola volta e `added` da 0 a 10 se sei al primo avvio. In PLAYING apri Stats, attendi e chiudi con un tocco. Il tempo deve ripartire da dove si era fermato. Una sconfitta conserva `added`. RESET lo azzera.

**F. Audio · specifica 10.** Fai partire un salto con un breakpoint dopo l'assegnazione a `MR0` in [play_sound](Dino/Source/timer/IRQ_timer.c#L35). Per `JUMP` verifica 1062. Rimuovi il breakpoint e ascolta il suono. Fermare il programma a ogni campione renderebbe impossibile giudicare il tono.

**G. Collisione e timeout separati · specifiche 11 e 12.** Metti un breakpoint sulla prima istruzione di `SVC_Handler` e lascia che il primo ostacolo ti colpisca. Nel gestore `game.time` dovrebbe essere ancora positivo. Esamina `game.score` e `best` prima di eseguire il confronto. In Registers, i bit IPSR di xPSR identificano SVCall con il valore 11. Dopo `reset_game` verifica READY. Ripeti superando gli ostacoli fino a esaurire il tempo, senza toccare Add Time. Stavolta all'ingresso del gestore `game.time` deve essere zero.

Per isolare il timeout mentre studi, **solo in una sessione di simulazione**, puoi fermarti in PLAYING prima che arrivi il primo ostacolo e impostare `game.time` a 1 in Watch. Alla successiva elaborazione attiva deve scattare la SVC. È una prova con stato impostato manualmente. Per verificare i dieci secondi e per il video fai poi una partita normale.

### Che cosa è già stato verificato

| Verifica | Esito disponibile |
|---|---|
| Compilazione per Cortex-M3 | Tutti i 16 sorgenti C di Dino compilati con Clang in modalità C90 con e senza `SIMULATOR`. Resta da verificare la build completa in Keil, compresi startup e collegamento. |
| Disegno su Linux | Controllati i limiti dello schermo, il cambiamento di occhi e zampe, il passaggio da Stats e la corrispondenza tra disegno incrementale e ridisegno completo. |
| Regole di gioco su Linux | Test superati per pausa, statistiche, bonus, punteggio, reset, velocità, tre partite simulate di 120 s e 49.152 combinazioni di salto. |
| Registri simulati su Linux | Test superati su tre pulsanti, cinque direzioni, pressioni mantenute, coda e sette effetti sonori. |
| Emulatore LandTiger | La calibrazione ha mostrato problemi di visualizzazione. La partita completa e l'eccezione in esecuzione restano da verificare. |
| Scheda fisica | Prova ancora da fare. La traccia a pagina 2 indica la LandTiger come piattaforma di valutazione e richiede il test prima della consegna. |

I test si rilanciano da `extrapoints` con un unico comando.

```bash
make -C tests
```

`make` legge le istruzioni nel [Makefile](tests/Makefile). `-C` gli dice di cambiare cartella prima di cercare il file. `tests` è il percorso della cartella da usare, così funzionano i riferimenti relativi a `../Dino/Source`.

- Prima dei test, `gcc -std=gnu90 -fsyntax-only` controlla la sintassi di `game.c` e `display.c`. `-std=gnu90` seleziona C90 con le estensioni GNU usate dagli header di prova. `-fsyntax-only` verifica il codice senza generare file oggetto. Questo controllo intercetta anche gli indici dichiarati nei `for`.
- `mktemp -d` crea una directory temporanea nuova. `-d` indica che si vuole una directory. Vi finiscono i tre eseguibili.
- `gcc` compila e collega i sorgenti. `-std=c11` seleziona C11, `-O2` abilita le ottimizzazioni, `-Wall` e `-Wextra` abilitano gruppi di avvisi e `-Werror` li tratta come errori. `-fsanitize=undefined,bounds` aggiunge controlli a runtime su comportamenti indefiniti e indici fuori dai limiti. Ogni `-I` indica una cartella di header. `-o` specifica il percorso dell'eseguibile.
- [game_test.c](tests/game_test.c) costruisce ingressi in memoria. 4096 valori ADC × 3 tipi di ostacolo × 4 numeri di pressioni = 49.152 casi. Chiama `SVC_Handler()` come funzione C, quindi verifica l'aggiornamento del record e il reset. La vera transizione di modalità va osservata sul Cortex-M3.
- [board_test.c](tests/board_test.c) usa [mock/LPC17xx.h](tests/mock/LPC17xx.h) per sostituire i registri con strutture C. Un esempio è abbassare il bit di un pulsante e chiamare il relativo handler. Per il suono controlla il numero di campioni e l'arresto del timer. La qualità sonora richiede un ascolto reale.

### Come riprodurre le sei anteprime

[display_test.c](tests/display_test.c) usa lo stesso LCD da 320 × 240 pixel del simulatore Linux. Il file [lcd.c](tests/mock/lcd.c) implementa `LCD_Clear`, `LCD_DrawLine` e `GUI_Text` in memoria. Il Makefile compila il vero `display.c`, la logica di `game.c` e il font `AsciiLib.c`. Per ottenere situazioni riproducibili imposta alcuni campi, come tipo dell'ostacolo e punti, e fa avanzare i salti con `game_tick`. Una prova confronta lo schermo aggiornato a ogni movimento con quello ricostruito dopo Stats. Anche un solo pixel diverso fa fallire il confronto.

Dalla cartella `extrapoints` puoi rigenerare le immagini con il comando seguente. I sei PNG nella cartella `anteprime` vengono sostituiti.

```bash
make -C tests previews
```

`make` legge il Makefile, `-C tests` entra in `tests` e `previews` seleziona la regola di esportazione. In aggiunta alle opzioni già spiegate, `-DPREVIEWS` abilita il codice che scrive le immagini e `-lpng` collega la libreria libpng. Per questa regola servono la libreria e i suoi header di sviluppo. Le normali prove con `make -C tests` funzionano anche senza libpng. L'esportatore converte RGB565 in RGB e replica ogni punto in un quadrato 2 × 2, ottenendo PNG da 640 × 480. Il raddoppio serve solo per leggere meglio le anteprime.

### Domande da esame

Prova a coprire la seconda colonna e a spiegare ogni risposta a voce. Poi riscrivi su un foglio `reset_game`, `jump`, `move_runner` e `SVC_Handler`. Per ciascuna indica chi la chiama e quali variabili modifica.

| Domanda | Controllo della risposta |
|---|---|
| Perché il triangolo richiede due salti anche se è alto 30 px? | Il suo bordo superiore parte da 44 px. La mascotte a terra è alta 28 px, più dei 18 px liberi sotto l'avviso. |
| Dove si conserva il fotogramma precedente? | Sul microcontrollore si conserva `last` con i dati per ridisegnare gli oggetti. La matrice LCD del test esiste solo sul PC. |
| Perché un interrupt KEY2 non basta per decidere il salto? | Il fronte può essere un rimbalzo. Servono la conferma del tasto e il controllo dello stato e dei salti disponibili. |
| Se si dimezzano i fotogrammi, il countdown si dimezza? | Il countdown dipende dai campioni RIT elaborati. Se il RIT continua a produrli, il main può recuperare gli aggiornamenti. |
| Perché alzando il potenziometro il salto sembra più lungo? | A parità di 0,8 s, il terreno percorre da 80 a 144 pixel. La quota massima rimane 40. |
| Come funziona la pausa senza fermare il timer? | Il programma continua a leggere gli ingressi. I ritorni anticipati di `game_tick` impediscono l'avanzamento della partita. |
| Perché si salvano i punti prima del reset? | `game.score` verrebbe azzerato. `best` sopravvive perché è esterno alla struttura. |
| Perché il test Linux da solo non dimostra la specifica 12? | Una normale chiamata C non esegue l'istruzione SVC, l'ingresso in Handler mode o il ritorno dall'eccezione. |

## 8. Come dichiarare il contributo AI

A pagina 3 della traccia del corso il docente chiede se hai usato AI, strumento e versione, per quali attività, come ti prepari all'esame e una breve spiegazione nel video. La pagina dice che i punti saranno ripartiti in funzione del codice scritto dall'AI. L'esempio del 70% descrive il criterio generale. Non definisce come pesare template, librerie, prove o singole righe del progetto. Da questi dati non si può calcolare il voto.

### Attribuzione per la versione attuale

| Provenienza | Contributo |
|---|---|
| Materiale del corso e librerie | Base Keil, startup, clock, GLCD, touch e timer dal campione 12 del lab 11. Riferimento per RIT e antirimbalzo dal campione 08. Esempi 09, 10 e 11 per joystick, potenziometro e speaker. Header CMSIS e del dispositivo. |
| Autore del progetto | Scelta del nome Claude Run, stile minimalista, immagini di riferimento, occhi animati, due loghi e avviso giallo volante, orientamento e statistiche. Compilazione e debug della versione precedente in Keil e confronto con il template. |
| OpenAI Codex (GPT-6) | Analisi della traccia, integrazione e adattamento dei template, tutto il codice nuovo, compresa la logica di gioco, gestione degli ingressi, SVC, grafica e audio. Anche test, simulatore Linux separato, progetto separato di calibrazione, guida e bozza del setup. |

### Testo proposto per il setup

> Sì, ho utilizzato OpenAI Codex (GPT-6). Ho scelto il nome Claude Run, la grafica minimalista, la rotazione della scheda e la gestione delle statistiche. Ho fornito le immagini di riferimento della mascotte e del logo di Claude e scelto i tre ostacoli e il colore dell’avviso volante. Ho eseguito prove di compilazione e debug in Keil sulla prima versione del progetto e confrontato la calibrazione con il template del corso.
>
> La base del progetto deriva dai template del corso per LandTiger e dalle librerie CMSIS. Codex ha integrato e adattato questi componenti e ha scritto tutto il codice nuovo della versione attuale. Ho utilizzato l’AI anche per progettare la logica del gioco, compresi stati, salti, ostacoli, bonus, punteggio e fine partita tramite SVC. Codex ha implementato la gestione degli ingressi, le collisioni, le sagome pixel art, le animazioni e gli effetti sonori e ha preparato i test e la bozza della documentazione.

**Autovalutazione da completare in prima persona.** Usa una frase verificabile per ogni capacità che dichiari. Puoi partire da questa struttura e sostituire le parentesi con risultati effettivi.

> Per prepararmi all’esame senza AI ho provato a [esercizio svolto senza assistenza]. Riesco a ricostruire autonomamente [funzioni o configurazioni] e l’ho verificato [prova ed esito]. Devo ancora esercitarmi su [argomenti specifici].

Se oggi stai iniziando lo studio, puoi scrivere provvisoriamente «Sto studiando il percorso di una pressione da EINT al RIT e alla logica di gioco. Devo ancora verificare quali parti riesco a ricostruire autonomamente». Aggiorna la frase prima della consegna. Capire una funzione e averne scritto il codice sono due contributi distinti.

### Cosa dire nel video in circa 20–25 secondi

> Ho scelto il tema di Claude Run, gli ostacoli, l’orientamento della scheda e le statistiche. Ho fornito le immagini di riferimento e svolto le prime prove in Keil. Ho usato OpenAI Codex, modello GPT-6, per integrare i template del corso e scrivere tutto il codice nuovo, inclusi la logica di gioco, gli interrupt, la SVC, la grafica e l’audio. Mi ha aiutato anche con test e documentazione.

Nel video di quattro minuti usa la tua voce. Puoi mostrare `main.c` e `game.c` mentre descrivi il contributo AI. Per i tempi della dimostrazione vedi [VERIFICA.md](VERIFICA.md). La traccia richiede una sessione di debug software con le finestre delle periferiche significative aperte. Le anteprime della guida servono per studiare.

### Prima di esportare il PDF

La bozza locale del setup si riferisce ancora alla versione precedente. Aggiornala con il nome Claude Run, i tre ostacoli, la configurazione effettiva e l'autovalutazione. Il file di progetto riporta CMSIS 6.2.0, mentre il log della build SW_DEBUG esaminata riporta **ARM::CMSIS 6.4.0**, Keil LPC1700_DFP 2.6.0, µVision 5.43.1.0 e ArmClang 6.24. Alcuni header CMSIS sono locali. Usa i dati della build finale e lo screenshot della configurazione davvero utilizzata, soprattutto se passerai a Windows.

Sostituisci eventuali affermazioni su prove ancora da fare con i risultati reali quando li avrai. Conserva la distinzione fra template, codice generato e modifiche personali successive. La guida è materiale di studio esterno al progetto da consegnare.
