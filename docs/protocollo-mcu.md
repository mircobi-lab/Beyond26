# Mackie Control: i byte che servono

Raccolto il 15 dicembre 2026 da tre descrizioni indipendenti, ricavate da chi
ha smontato il protocollo con un monitor MIDI. Mackie non ha mai pubblicato la
specifica, quindi non esiste una fonte ufficiale: dove le tre non vanno
d'accordo lo scrivo, e quel pezzo resta da verificare col Push e con Logic
davanti.

Fonti:

- NicoG60, TouchMCU, `doc/mackie_control_protocol.md`
  https://github.com/NicoG60/TouchMCU/blob/main/doc/mackie_control_protocol.md
- Do-sth-sharp, libMackieControl, `doc/MackieControl.md`
  https://github.com/Do-sth-sharp/libMackieControl/blob/main/doc/MackieControl.md
- htlab.net, "Mackie Control Protocol", tre settimane di reverse engineering
  https://htlab.net/computer/protocol/mackie-control/MackieControlProtocol_EN.pdf

## Intestazione dei sysex

    F0 00 00 66 dd <comando> <dati...> F7

`00 00 66` e' l'identificativo di Mackie. `dd` dice che apparecchio siamo:

| dd | Apparecchio |
|---|---|
| 05 | HUI |
| 10 | Logic Control |
| 11 | Logic Control XT |
| 14 | Mackie Control Universal |
| 15 | Mackie Control XT |

Noi ci presentiamo come `14`, Mackie Control Universal: e' quello che Logic
riconosce da solo e quello che Resolve accetta per il Fairlight.

## Comandi sysex

| Comando | Cosa fa | Dati |
|---|---|---|
| 00 | Interrogazione apparecchio | |
| 01..04 | Aggancio con l'host | numero di serie nei byte 5-11, sfida o risposta nei 12-15 |
| 0A | Clic dei tasti trasporto | 0 spento, altro acceso |
| 0B | Risparmio della retroilluminazione | 0 spento, altro acceso; poi i minuti |
| 0C | Fader che si muovono senza tocco | 0 tocco attivo |
| 0E | Sensibilita' del tocco sul fader | canale, valore |
| 0F | Vai fuori linea | |
| 10 | Display del time code | dati dal byte 6, da destra a sinistra |
| 11 | Display dell'assegnazione, due cifre | byte 6-7 |
| 12 | LCD | posizione, poi i caratteri |
| 13 / 14 | Versione: domanda e risposta | risposta in ASCII |
| 20 | Modo del meter per canale | canale, maschera: 1 LED di segnale, 2 tenuta del picco, 4 meter sull'LCD |
| 21 | Modo globale del meter sull'LCD | 0 orizzontale, altro verticale |
| 61 | Tutti i fader al minimo | |
| 62 | Tutti i LED spenti | |
| 63 | Azzeramento | |
| 72 | Colore delle strisce | otto byte, uno per striscia |

Il `72` non sta in nessun manuale: e' il messaggio con cui la X-Touch di
Behringer colora le scritte, e Logic 11.2 lo manda a qualsiasi cosa registrata
come Mackie Control. Un byte per striscia: 0 spento, 1 rosso, 2 verde, 3
giallo, 4 blu, 5 magenta, 6 ciano, 7 bianco. Per noi vale oro, perche' da li'
prendiamo il colore della traccia e lo mettiamo sul pad. Resta da controllare
se Logic lo rimanda quando cambi banco.

## LCD, comando 12

    F0 00 00 66 14 12 pp c c c ... F7

`pp` e' la posizione di partenza, da `00` a `6F`. Da `00` a `37` e' la riga di
sopra, da `38` a `6F` quella di sotto: due righe da 56 caratteri. Al massimo
112 caratteri in un messaggio.

I caratteri sono ASCII normale. Due fonti su tre lo dicono, e la terza si
contraddice da sola: la sua tabella dice che il byte e' l'ASCII meno 0x20, ma
il suo esempio scrive gli asterischi con `2A`, che e' l'ASCII dell'asterisco.
Noi mandiamo ASCII puro e lo verifichiamo appena c'e' il Push collegato.

## Fader

Pitch bend, 14 bit, 0 in basso e 16383 in alto. Canale 1 per il fader 1 fino
al canale 8 per l'ottavo, canale 9 per il master.

Il tocco e' una nota: 104 per il primo fino a 111 per l'ottavo, 112 per il
master. Il Push non ha fader motorizzati, quindi il tocco lo fingiamo noi
quando si gira un rotativo, altrimenti Logic non registra il movimento.

## Rotativi (V-Pot)

Girando: CC da 16 a 23 sul canale 1. Il valore e' relativo. Il bit 6 e' il
verso e i sei bit bassi sono gli scatti: `01` e' uno scatto a destra, `41` e'
uno scatto a sinistra. Quindi scatti = valore % 64, verso negativo se valore
>= 64.

Premendo: note da 32 a 39.

Anello di LED intorno al rotativo: CC da 48 a 55. Il valore e' `0 S M M V V V V`:

| Pezzo | Cosa |
|---|---|
| S, bit 6 | il LED piccolo sotto il rotativo |
| M M, bit 5-4 | il modo del disegno |
| V V V V, bit 3-0 | quanti LED accesi, da 0 a 11 |

I quattro modi: 0 un punto solo, 1 taglio e spinta dal centro, 2 riempimento
da sinistra, 3 ventaglio simmetrico dal centro. Il pan vuole il modo 1, un
mandata vuole il 2.

## Meter

Channel pressure, `D0 sv`: `s` e' la striscia da 0 a 7, `v` e' il livello. Da
`0` (spento) a `C` (0 dB, rosso). `E` accende la spia di sovraccarico e `F` la
spegne.

## Tasti

Note sul canale 1. Premuto e' Note On con velocity 127, lasciato e' velocity 0.
Per accendere il LED si manda la stessa nota: velocity 0 spento, 1 lampeggia,
127 acceso.

| Note | Tasti |
|---|---|
| 0-7 | Rec delle otto strisce |
| 8-15 | Solo |
| 16-23 | Mute |
| 24-31 | Select |
| 32-39 | Pressione dei rotativi |
| 40-45 | Assegnazione: Track, Send, Pan, Plug-in, EQ, Instrument |
| 46-49 | Banco a sinistra, a destra; canale a sinistra, a destra |
| 50 | Flip |
| 51 | Vista globale |
| 52 | Nome/Valore |
| 53 | SMPTE/Battute |
| 54-61 | F1-F8 |
| 62-69 | Vista globale: MIDI, ingressi, audio, strumenti, aux, bus, uscite, utente |
| 70-73 | Shift, Option, Control, Alt |
| 74-78 | Automazione: lettura, scrittura, trim, tocco, aggancio |
| 79 | Gruppo |
| 80-83 | Salva, Annulla, Esci, Invio |
| 84-90 | Marcatore, Nudge, Ciclo, Drop, Replace, Clic, Solo |
| 91-95 | Indietro, Avanti, Stop, Play, Record |
| 96-99 | Freccia su, giu', sinistra, destra |
| 100 | Zoom |
| 101 | Scrub |
| 102-103 | Tasti utente A e B |
| 104-112 | Tocco dei fader, master compreso |
| 113-115 | LED SMPTE, LED battute, spia del solo |

La terza fonte mette le frecce a 96-97 e poi Scrub 98, Zoom 99, sinistra 100 e
destra 101. Le altre due dicono frecce 96-99, Zoom 100, Scrub 101, ed e'
quello che implementiamo.

## Time code

Dieci cifre a sette segmenti, CC da 64 a 73 sul canale 16. Il bit 6 del valore
accende il punto, i bit bassi sono il carattere.

Due fonti su tre dicono che il CC 64 e' la cifra piu' a destra, cioe' si
scrive da destra a sinistra come il comando sysex 10. La terza dice il
contrario. Andiamo con la maggioranza e lo guardiamo in faccia al primo
collaudo.

## Quello che resta da verificare col Push in mano

1. Se l'LCD si accontenta dell'ASCII puro.
2. Il verso delle cifre del time code.
3. Se le due cifre dell'assegnazione stanno sui CC 74-75 oppure 74-76.
4. Se Logic vuole una risposta all'interrogazione (comando 00) o se si
   accontenta di vedere una porta chiamata come una Mackie Control.
5. Se il colore delle strisce (comando 72) arriva anche quando si cambia banco.
