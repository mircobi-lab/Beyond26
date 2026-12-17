Prima versione da provare. Il Push 2 si presenta ai programmi di montaggio come
una Mackie Control: nomi delle tracce, fader, pan, mute, solo, trasporto e
tempo passano tutti dal Push.

## Cosa c'e' dentro

Il motore del protocollo Mackie, la mappa dei tasti del Push, il mixer a otto
strisce disegnato sul display da 960x160 e la porta MIDI che l'app apre da
sola. Il colore di ogni traccia arriva da Logic e finisce sul pad, cosi' il
banco sul Push ha gli stessi colori che vedi sullo schermo.

Cosa fa ogni tasto sta in `docs/pannello-beyond26.md`.

## Quale file scaricare

- `Beyond26-mac.pkg`: installer per Mac Intel, firmato e notarizzato da Apple. Doppio clic e mette l'app in Applicazioni
- `Beyond26-macOS-Intel.zip`: la stessa app per Mac con processore Intel, da macOS 12 in su
- `Beyond26-Windows-x64.zip`: Windows a 64 bit
- `Beyond26-Linux-x86_64.tar.gz`: Linux a 64 bit

Se in una release il `.pkg` non c'e', quella versione non e' firmata: su Mac, la prima volta,
tasto destro sull'app, Apri, e poi Apri di nuovo nella finestra che compare.

## Come si attacca

Su Mac e su Linux Beyond26 apre da solo una porta MIDI che si chiama
"Beyond26". In Logic: Preferenze, Superfici di controllo, Imposta, aggiungi una
Mackie Control e scegli ingresso e uscita "Beyond26".

Su Windows il sistema non lascia creare porte MIDI a un programma: serve una
porta ad anello (loopMIDI o simili) e si sceglie a mano dalle due tendine nella
finestra di Beyond26.

Il Push va attaccato via USB e acceso. Beyond26 usa la porta User e ce lo mette
da solo, cosi' la porta Live resta libera; quando chiudi, lo rimette com'era.

## Cosa resta da verificare

Il protocollo della Mackie non e' mai stato pubblicato: quello che c'e' qui
dentro viene dal confronto fra tre descrizioni indipendenti, e su cinque punti
le tre non vanno d'accordo. Sono elencati in fondo a `docs/protocollo-mcu.md`,
il piu' importante dei quali e' il verso in cui scorrono le cifre del tempo.

Se qualcosa non torna, serve sapere tre cose: se sul display compaiono i nomi
delle tracce, se i rotativi muovono i pan, e in che verso scorre il tempo.

## Cosa non c'e' ancora

I profili per Final Cut e per DaVinci Resolve. Final Cut non ha un supporto
per le superfici di controllo e vuole un ponte che trasformi il MIDI in
scorciatoie; Resolve accetta una Mackie Control solo per il mixer Fairlight.
Per questo due file di pad restano spente: sono il posto dove andranno quelle
scorciatoie.
