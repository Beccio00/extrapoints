# Claude Run · Simulatore Linux

Dalla cartella `extrapoints` avvia il gioco con

```bash
make -C simulator run
```

`make` controlla se serve ricompilare i sorgenti. `-C simulator` gli fa aprire la cartella del simulatore prima di leggere il Makefile. `run` è la regola che costruisce e avvia l'eseguibile. Se hai modificato `game.c` o `display.c`, basta rilanciare lo stesso comando.

Puoi avviare direttamente il binario con `./simulator/claude-run`. Il prefisso `./` parte dalla cartella corrente, `simulator/` è la sottocartella e `claude-run` è il programma. Con `./simulator/claude-run --no-audio` l'opzione `--no-audio` evita del tutto l'apertura del dispositivo audio. Per giocare serve una sessione grafica Linux.

![Simulatore in READY](anteprima.png)

## Prima partita

Premi **Invio**. Per il mezzo logo arancione premi **Spazio** una volta. Per il logo alto o il triangolo giallo, lascia il tasto e ripremilo vicino al culmine, dopo circa 0,4 secondi di gioco. Con **L** hai quattro volte più tempo per esercitarti. Per ogni ostacolo superato guadagni 10 punti per il moltiplicatore del momento.

| Comando | Risultato |
|---|---|
| Invio | INT0, avvia da READY e riparte dopo una sconfitta |
| Spazio | KEY2, salto o doppio salto. Tenerlo premuto genera un solo evento |
| P | KEY1, pausa o ripresa del gioco |
| Frecce e C | Joystick e pressione centrale per i bonus. Puoi usare anche i pulsanti a destra |
| T oppure clic su Add Time | Aggiunge 10 secondi |
| S oppure clic su Stats | Mostra le statistiche. Per chiuderle premi S o fai clic sul display |
| Cursore ADC oppure + e − | Potenziometro da 100 a 180 px/s. Il valore iniziale è 140 px/s |
| L | Alterna velocità normale e tempo rallentato a un quarto |
| F | Ferma o riavvia l'orologio del simulatore |
| N | Ferma l'orologio e avanza di un tick. Tieni premuto per ripetere |
| M | Attiva o disattiva gli effetti sonori |
| R | Torna a READY e azzera record e tempo aggiunto |
| Esc | Chiude il gioco |

**P e F hanno due scopi diversi.** P porta il gioco in PAUSED e lascia attivo il riconoscimento di KEY1. F ferma il simulatore conservando lo stato esatto della partita. Quando appare STOP, ogni comando di gioco viene applicato in un singolo tick e il simulatore resta fermo. Se cambi finestra mentre corri, il programma si ferma automaticamente. Al ritorno premi F.

## Un esperimento da fare con la guida

1. Premi Invio e subito F. Il pannello mostra PLAYING e STOP.
2. Premi Spazio. La quota `game.y` diventa 1 e `game.jumps` vale 1.
3. Avanza con N fino a `game.jump_tick = 40`. La quota è 40 pixel. Premi Spazio di nuovo. Il contatore del salto riparte da 1 e `game.jumps` diventa 2.
4. Premi F per riprendere. Confronta il risultato con il capitolo 4 della [guida](../GUIDA_DINO.md#4-le-regole-di-gioco).

Il cursore ADC modifica la distanza percorsa per tick. Il pulsante L rallenta tutto, compreso il countdown. Ogni tick rappresenta sempre 10 ms di gioco, anche quando richiede 40 ms reali. Lo schermo mostra i secondi arrotondati in alto e il pannello riporta i tick rimanenti.

## Come funziona

- [main.c](main.c) traduce tastiera e mouse in `Input`, fa avanzare il tempo di gioco e richiama [game_tick](../Dino/Source/game.c). In caso di sconfitta chiama la funzione C `SVC_Handler` e mostra causa e punteggio a destra.
- [panel.c](panel.c) visualizza il pannello e ingrandisce di due volte lo schermo prodotto da [display.c](../Dino/Source/display.c). [lcd.c](../tests/mock/lcd.c) è lo stesso display in memoria usato dalle prove delle anteprime.
- [audio.c](audio.c) usa [IRQ_timer.c](../Dino/Source/timer/IRQ_timer.c) con registri simulati. Riproduce a 48 kHz i campioni inviati al DAC. Se SDL segnala che manca il dispositivo, il gioco prosegue in silenzio.
- Il simulatore è esterno al progetto Keil e allo ZIP. Non esercita calibrazione, antirimbalzo fisico, NVIC, eccezione ARM o prestazioni del display reale.

## Compilazione e test

Servono un compilatore C11, Make e SDL2. Il [Makefile](Makefile) cerca prima SDL2 con `pkg-config`. Su questo portatile usa in alternativa gli header dell'SDK Freedesktop di Flatpak e la libreria SDL2 di sistema. Non occorre lanciare Flatpak.

`make -C simulator test` seleziona la regola `test`, che avvia il binario con `--test`. Questa opzione usa i driver virtuali SDL e verifica input, timer, comandi di studio, rendering, audio simulato, bonus, sconfitta e reset senza aprire finestre. Per le prove della logica del gioco e dei registri usa anche `make -C tests`, che entra invece nella cartella dei test di Dino ed esegue la regola predefinita.
