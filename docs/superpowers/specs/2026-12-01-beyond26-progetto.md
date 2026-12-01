# Beyond26 - il Push 2 come superficie di controllo

Documento di progetto, 1 dicembre 2026.

## Perche'

Il Push 2 e' fuori produzione da quando c'e' il Push 3, e in giro ce ne sono
migliaia che fanno da fermacarte. Dentro pero' c'e' tutto quello che serve a
una superficie di controllo da montaggio: 64 pad a colori, 65 tasti, 11
rotativi, una striscia e un display da 960x160. Rimetterlo al lavoro davanti a
Logic, a Final Cut e a Resolve costa molto meno che comprare un pannello
nuovo, e il pannello nuovo quelle cose le fa uguali.

Non e' solo un discorso di risparmio: e' una periferica che altrimenti finisce
in un cassetto o in discarica, e invece puo' lavorare altri dieci anni.

## Cosa accettano i tre programmi

Non sono sullo stesso piano, e conviene saperlo prima di scrivere una riga.

**Logic.** Parla Mackie Control e HUI di suo. Una Mackie Control collegata
viene riconosciuta da sola quando Logic si apre; le HUI si aggiungono a mano
scegliendo le porte MIDI. La comunicazione e' a due vie, quindi Logic ci
rimanda nomi delle tracce, livelli e posizione, e quella roba la scriviamo sul
display del Push. E' il bersaglio migliore: supporto vero, ritorno vero.

**Final Cut.** Non ha nessun supporto per le superfici di controllo. La strada
che usano tutti e' CommandPost, gratuito e open source, che fa da ponte: legge
il MIDI e lo trasforma in scorciatoie da tastiera, voci di menu e comandi del
Command Set. Tangent, Monogram e Loupedeck si appoggiano ufficialmente a lui
per Final Cut. Funziona bene in andata; in ritorno Final Cut non racconta
quasi niente, quindi sul display ci scriviamo quello che sappiamo noi.

**Resolve.** E' il piu' chiuso dei tre, nonostante sia di BlackMagic. Accetta
pannelli compatibili HUI e MCU fino a otto fader, ma solo per il mixer
Fairlight, e il controllo MIDI e' limitato a otto canali. Fuori dall'audio non
c'e' MIDI: si passa per i tasti o per lo scripting. Resolve Studio espone lo
scripting esterno, la versione gratuita vuole uno script che gira dentro
Resolve.

## I tre profili

Una app sola con tre profili, non tre app. Il motore MCU serve a Logic e al
Fairlight di Resolve, i tasti servono a Final Cut e alla pagina colore di
Resolve: cambia quello che c'e' scritto sul display e il colore dei pad, il
resto e' lo stesso.

| Profilo | Come parla | Cosa torna indietro |
|---|---|---|
| Logic | porta MIDI virtuale, protocollo MCU | nomi, livelli, tempo: tutto sul display |
| Final Cut | porta MIDI virtuale verso CommandPost, oppure tasti | poco: lo stato lo teniamo noi |
| Resolve | MCU per il Fairlight, tasti e scripting per il resto | parziale, e solo con Studio |

## Cosa si riusa da Old Machine Rebirth

La meta' hardware e' gia' scritta e collaudata:

- il display USB, con la conversione a 960x160 e il filo che lo tiene vivo
- la tavolozza dei LED, i colori per famiglia e il lampeggio fatto dal Push
- la mappa dei 65 tasti, degli 11 rotativi e della striscia
- la faccenda della porta User e del modo, che da sola vale un pomeriggio
- il disegnatore dello schermo in stile MBStudio, onda compresa
- le tre lingue, con la tabella che tiene l'italiano come chiave
- la compilazione su GitHub per Mac, Windows e Linux

Si prende dal repo con FetchContent, come abbiamo fatto col motore di Sample
Forge: niente copie, cosi' una correzione la si fa una volta sola. I file che
servono (display, protocollo, schermo, lingue, stile) non dipendono dal
campionatore; il pannello invece e' legato alla macchina e in Beyond26 si
riscrive.

## Cosa manca, ed e' tutto da fare

- una porta MIDI virtuale, cosi' i programmi ci vedono come un apparecchio
- il motore MCU: fader, V-Pot, tasti, display a due righe da 56 caratteri,
  time code, e il ritorno che aggiorna il nostro schermo
- un mandatore di tasti per macOS, che vuole il permesso di Accessibilita'
- i profili, in file di testo leggibili, cosi' chi vuole si fa il suo
- il ponte con lo scripting di Resolve, per ultimo

## Primo passo

Logic con MCU e il ritorno sul display. E' la prova che dice se vale la pena:
se i nomi delle tracce compaiono sul Push e i rotativi muovono i volumi, il
resto e' lavoro, non ricerca.

## Il nome e i marchi

Nell'interfaccia non ci va nessun marchio di altri, come nel campionatore.
Possiamo dire che funziona con quei programmi, perche' e' vero; non possiamo
far sembrare che siano loro a sostenerlo.

## Fonti

- Apple, Control Surfaces Support Guide for Logic Pro:
  https://support.apple.com/guide/logicpro-css/toc
- CommandPost: https://commandpost.fcp.cafe/
- Manuale Resolve, supporto ai pannelli di terze parti per il mixaggio:
  https://www.blackmagicdesign.com/support/family/davinci-resolve-and-fusion
