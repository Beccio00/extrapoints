# Claude Run · Guida alla prova

## Avvio in Keil

Apri `Dino/Dino.uvprojx`, scegli **SW_DEBUG** e usa **Rebuild all target files**. Avvia il debug software con `-pLPC1768 -dLandTiger`, lascia completare `SystemInit` senza breakpoint e tocca le tre croci una alla volta, rilasciando fra un tocco e il successivo. Il driver usa queste posizioni per trasformare le letture del pannello in coordinate LCD. Se la calibrazione è degenere, ricomincia.

Per la LandTiger fisica scegli il target **LandTiger_LPC1768 (release)**. Tienila ruotata di 90° in senso orario. La fila di tasti finisce a sinistra. Dall'alto trovi **KEY1** per la pausa, **KEY2** per saltare, **INT0** per iniziare e **RESET** per azzerare la scheda. Sulla scheda ruotata muovi il joystick nella direzione indicata nel gioco.

| Richiesta del gioco | Se l'emulatore mostra la scheda verticale | Pin |
|---|---|---|
| UP | Sinistra | P1.27 |
| DOWN | Destra | P1.28 |
| LEFT | Giù | P1.26 |
| RIGHT | Su | P1.29 |
| CENTER | Premi il centro | P1.25 |

## Cosa controllare

1. **Partenza**. Al reset controlla 0 punti, ×1, 10 s e scena vuota. INT0 avvia la corsa. Tieni premuto KEY2 e verifica che produca un salto solo. Il mezzo logo si supera con un salto. Per il logo intero e il triangolo volante salta prima, rilascia e ripremi vicino al culmine, circa 0,4 s dopo. Verifica che la mascotte alterni le zampe, batta le palpebre e guardi in alto in volo.
2. **Velocità**. Ruota il potenziometro da un estremo all'altro durante la corsa. Verifica che il tempo continui a scendere di un secondo al secondo. In Watch controlla `adc_value` (0–4095) e `game.distance`. Un salto singolo sale di 40 px, mentre il logo intero arriva a 44 px e la punta del triangolo oscilla tra 44 e 48 px.
3. **Bonus e pausa**. Premi KEY1 con un bonus attivo. Controlla che `game.time`, `game.bonus_time`, posizione e salto rimangano fermi anche provando gli altri ingressi. Riprendi con KEY1. Prova risposta giusta, errata e mancata. Durante il bonus gli ostacoli presenti continuano, quelli nuovi aspettano.
4. **Touch**. Tieni premuto Add Time. Si devono aggiungere solo 10 s. Apri Stats, attendi qualche secondo e tocca per tornare alla stessa situazione. Prova di nuovo dopo una partita e verifica che `added` conservi il totale.
5. **Fine partita**. Metti un breakpoint su `SVC_Handler`. Prova sia la collisione sia il timeout. Prima del reset confronta `game.score` e `best`. Dopo il reset verifica il record anche con una partita peggiore e controlla che INT0 riavvii il gioco.
6. **Scheda**. Ripeti i controlli sulla LandTiger, confronta i tempi con un cronometro, verifica la risposta del touch e ascolta gli effetti. Il simulatore può avere una resa audio diversa.

## Perché il codice è diviso così

- Le interruzioni esterne segnalano la pressione. Il RIT conferma i livelli ogni 10 ms e accoda gli ingressi. Così un tasto tenuto premuto non diventa un doppio salto.
- `main.c` consuma i campioni e chiama `game_tick` per ciascuno. `game.c` usa centesimi di secondo. `display.c` disegna al massimo ogni quattro tick e cancella gli oggetti mobili nelle posizioni precedenti prima di ridisegnarli. Un disegno lento può ridurre i fotogrammi senza allungare il countdown.
- Il RIT aggiorna l'ADC. TIMER0 scandisce invece i 45 campioni della sinusoide inviata al DAC. Il tono cambia modificando l'intervallo tra i campioni.
- Una perdita restituisce `LOSE` al main. L'istruzione `svc 0` provoca l'eccezione che esegue il confronto del record e ripristina la partita. `best` e `added` sono fuori da `Game` e sopravvivono al suo azzeramento.

## Prove su Linux

Dalla cartella che contiene questo documento esegui `make -C tests`. `make` legge il Makefile e avvia le tre prove. `-C tests` gli fa cambiare cartella prima di leggere le istruzioni, così i percorsi relativi dei sorgenti sono corretti.

Il Makefile usa `mktemp -d` per creare una directory temporanea nuova. `gcc` compila e collega i file C elencati. `-std=c11` seleziona lo standard C11, `-O2` abilita le ottimizzazioni, `-Wall` e `-Wextra` attivano gli avvisi e `-Werror` li tratta come errori. `-fsanitize=undefined,bounds` verifica a runtime i comportamenti indefiniti e gli indici degli array. Ogni `-I` aggiunge una cartella per gli header, mentre `-o` specifica dove scrivere l'eseguibile. I tre programmi vengono poi eseguiti dalla directory temporanea.

I test coprono la logica, tre partite simulate di 120 secondi e le routine degli ingressi e dell'audio con registri simulati. Chiamano direttamente l'handler SVC. La calibrazione fisica, la vera eccezione e la resa su LCD e speaker richiedono la prova in Keil e sulla LandTiger. La prova grafica confronta i fotogrammi incrementali con il ridisegno completo. Per rigenerare le sei immagini di `anteprime/` usa `make -C tests previews`. La regola `previews` abilita l'esportatore con `-DPREVIEWS` e collega libpng con `-lpng`. Vedi [la guida](GUIDA_DINO.md#come-riprodurre-le-sei-anteprime).

## Video di quattro minuti

| Tempo | Dimostrazione con la tua voce |
|---|---|
| 0:00–0:35 | Target SW_DEBUG, finestre delle periferiche, orientamento, calibrazione e INT0 |
| 0:35–1:35 | Salto, doppio salto, audio, regolazione della velocità e punti |
| 1:35–2:30 | Pausa, bonus, moltiplicatore, Add Time e Stats |
| 2:30–3:30 | Collisione e timeout con passaggio in SVC, record e riavvio |
| 3:30–4:00 | Scelte personali, template e parti effettivamente scritte con Codex |

Le bozze del setup e dello ZIP precedono Claude Run. Prima della consegna aggiorna nome e ostacoli e completa il documento setup con la configurazione reale e la tua autovalutazione. Riesportalo in PDF e aggiorna `extrapoints.zip` con il progetto provato, il PDF definitivo e il video MP4 o AVI.
