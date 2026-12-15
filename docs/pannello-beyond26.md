# Cosa fa ogni tasto del Push, profilo Logic

Prima prova. Niente e' sacro: provalo e dimmi cosa spostare.

## In alto

| Sul Push | Cosa fa in Logic |
|---|---|
| Gli otto rotativi | i V-Pot: pan, mandate, parametri del plug-in, secondo l'assegnazione |
| Rotativo grande | il fader generale |
| Gli otto tasti sotto i rotativi | premere il V-Pot (azzera il pan, apre il parametro) |
| Gli otto tasti sotto il display | assegnazione: Traccia, Mandata, Pan, Plug-in, EQ, Strumento, Flip; l'ottavo e' libero |

Flip scambia i rotativi con i fader. Il Push non ha fader motorizzati, quindi
quando giri un rotativo in Flip il programma riceve prima un finto tocco, poi
il movimento, poi il rilascio: senza quello Logic non registra niente.

## I pad

Le quattro file in basso sono le otto strisce.

| Fila | Cosa |
|---|---|
| quinta dall'alto | Rec, rosso |
| sesta | Solo, ambra |
| settima | Mute, blu |
| ottava, in basso | Select, col colore che Logic da' alla traccia |

Un pad spento vuol dire che li' non c'e' nessuna traccia.

Le quattro file in alto:

| Fila | Cosa |
|---|---|
| prima | vista globale: MIDI, ingressi, audio, strumenti, aux, bus, uscite, utente |
| seconda | automazione: scrittura, trim, tocco, aggancio |
| terza e quarta | spente |

Le due file spente sono volute: la Mackie Control non ha sessantaquattro
funzioni. Quei pad sono il posto dove andranno le scorciatoie di Final Cut e di
Resolve, che di tasti ne vogliono tanti.

## La colonna a destra dei pad

Gli otto tasti scena fanno F1..F8, con F1 in alto. In Logic sono i comandi che
ti sei assegnato tu.

## I tasti del trasporto e gli altri

| Sul Push | Cosa fa |
|---|---|
| Play, Stop, Record | play, stop, record |
| Page sinistra / destra | indietro / avanti |
| Freccia sinistra / destra | banco di otto tracce indietro / avanti |
| Freccia su / giu' | una traccia indietro / avanti |
| Shift, Select, Mute, Solo | i quattro modificatori della Mackie: Shift, Option, Control, Alt |
| Metronomo | clic |
| Note Repeat | ciclo |
| Undo | annulla |
| Delete | esci |
| Convert | salva |
| Automate | automazione in lettura |
| New | replace |
| Duplicate | drop |
| Fixed Length | nudge |
| Add Track | marcatore |
| Add Device | gruppo |
| Quantize | invio |
| Double Loop | solo generale |
| Ottava giu' / su | zoom / scrub |
| Device | nome o valore |
| Browse | vista globale |
| Clip | SMPTE o battute |
| User, Session | i due tasti liberi della Mackie |

## La striscia a sinistra

Fa da rotella: il dito che scorre manda gli scatti del jog, in avanti e
indietro. Il primo tocco non muove niente, serve solo a dire da dove si parte.

## Il display

Fascia in alto: il nome, il profilo e il tempo che manda il programma. Sotto,
una colonna per traccia con il filetto del suo colore, il nome, il valore del
rotativo, l'anello del pan, il livello e le quattro spie.

Il colore della traccia arriva da un messaggio che non sta in nessun manuale
(il comando 72), quello con cui le X-Touch colorano le scritte: Logic lo manda
a chiunque si presenti come Mackie Control. Se un giorno smettesse di
mandarlo, i pad di Select tornerebbero tutti bianchi e il resto funzionerebbe
lo stesso.

## Come si attacca

Su Mac e su Linux Beyond26 apre da solo una porta MIDI che si chiama
"Beyond26". In Logic si va nelle superfici di controllo, si aggiunge una Mackie
Control e si scelgono ingresso e uscita "Beyond26".

Su Windows il sistema non lascia creare porte MIDI a un programma: li' serve
una porta ad anello (loopMIDI o simili) e si sceglie a mano dalle due tendine
nella finestra.
