# Beyond26

Il Push 2 come superficie di controllo per Logic, Final Cut e DaVinci Resolve.

Il Push 2 e' fuori produzione da quando c'e' il Push 3, e in giro ce ne sono
migliaia fermi in un cassetto. Dentro pero' c'e' tutto quello che serve a una
superficie da montaggio: 64 pad a colori, 65 tasti, 11 rotativi, una striscia
e un display da 960x160. Questo progetto glieli fa usare davanti ai programmi
di montaggio e di missaggio, invece di comprare un pannello nuovo che fa le
stesse cose.

## A che punto siamo

Fatto: il motore Mackie Control, la mappa dei tasti del Push, il mixer a otto
strisce sul display, la porta MIDI virtuale e la compilazione su GitHub per
Mac, Windows e Linux.

Da fare: provarlo davanti a Logic, poi il mandatore di tasti per Final Cut con
CommandPost, poi il ponte con lo scripting di Resolve.

## Dove guardare

- `docs/superpowers/specs/2026-12-01-beyond26-progetto.md`: il progetto, i tre
  profili e cosa accetta ciascun programma
- `docs/protocollo-mcu.md`: i byte del protocollo Mackie, con la fonte di
  ognuno e le cose ancora da verificare
- `docs/pannello-beyond26.md`: cosa fa ogni tasto del Push nel profilo Logic

## Come si compila

Non si compila a mano: ogni volta che si manda su un commit, GitHub costruisce
l'app per Mac, Windows e Linux e la mette fra gli artefatti da scaricare, nella
pagina Actions.

## Cosa viene da fuori

La meta' che parla col Push viene da
[Old_Machine_Rebirth](https://github.com/mircobi-lab/Old_Machine_Rebirth):
display, protocollo, stile e marchio si prendono da li' con FetchContent,
senza copiarli, cosi' una correzione si fa una volta sola.

Niente marchi di altri nell'interfaccia: che funzioni con quei programmi e' un
fatto, non un patrocinio.
