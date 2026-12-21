# Claude Run

Gioco a scorrimento orizzontale in C per la scheda LandTiger LPC1768, sviluppato per il corso di Architetture dei Sistemi di Elaborazione. Il simulatore Linux usa gli stessi sorgenti per logica, grafica ed effetti sonori.

![Claude Run nel simulatore Linux](simulator/anteprima.png)

## Giocare su Linux

Servono un compilatore C11, GNU Make e SDL2 con gli header di sviluppo. Dalla radice del progetto esegui

```bash
make -C simulator run
```

`make` compila il programma se necessario, `-C simulator` seleziona la cartella e `run` avvia il gioco.

Premi **Invio** per partire, **Spazio** per saltare e **P** per la pausa. Per il logo alto e il triangolo giallo premi di nuovo Spazio vicino al culmine del salto. Usa le frecce o **C** per il bonus e fai clic su **Add Time** per aggiungere 10 secondi. Il [manuale del simulatore](simulator/README.md) spiega anche come avanzare di un tick alla volta.

## LandTiger e Keil

Apri [Dino.uvprojx](Dino/Dino.uvprojx) in Keil µVision 5. Seleziona `SW_DEBUG` per l'emulatore oppure `LandTiger_LPC1768 (release)` per la scheda. La [guida al codice](GUIDA_DINO.md) descrive le periferiche e il contributo AI. La [procedura di verifica](VERIFICA.md) elenca le prove ancora da eseguire su hardware. Il progetto [test](test/test.uvprojx) isola la calibrazione del touch.

## Test

- `make -C tests` entra in `tests` ed esegue le prove della logica, dei registri simulati e del disegno.
- `make -C simulator test` entra in `simulator` e avvia la prova SDL con audio e video virtuali.

Il repository esclude la traccia del corso, gli archivi di partenza, le bozze di consegna e i file generati dalla compilazione.
