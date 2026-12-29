# Rundenzähler · Pit Wall LED und Shōji

Visuelle Spezifikation für die vorhandene Allegro-Rennanzeige. In den Optionen stehen **Pit Wall LED** und **Shōji** zur Wahl. Beide zeigen bei identischem Rennstand dieselben Werte, Positionen, Grundlinien und Bewegungen. Die Wahl betrifft nur das Erscheinungsbild. Rennstand, Zeitmessung, Wertung und Bedienung bleiben unverändert. Im Bild selbst gibt es keine Bedienelemente, Farbnamen oder Theme-Titel.

## 1 · Bildaufteilung

Die Referenzfläche misst **800 × 480 Pixel** auf 7 Zoll bei etwa 3 m Abstand. Ursprung oben links, X nach rechts, Y nach unten. Ein Bildanker bezeichnet die linke obere Ecke der gesamten SVG-Fläche einschließlich Transparenz. Bei Text bezeichnen X und Y die horizontale Mitte und die alphabetische **Grundlinie**. Alle Maße in Pixeln. Die Schriftgröße bezeichnet den Schriftgrad, nicht die Höhe der sichtbaren Kontur.

| Spur von links | X links | X Mitte | X Farbleiste und Tor | Spurfarbe |
|---|---:|---:|---:|---|
| 1 | 0 | 100 | 5 | Rot `#FF5355` |
| 2 | 200 | 300 | 205 | Grün `#44F38C` |
| 3 | 400 | 500 | 405 | Cyan `#33E5FF` |
| 4 | 600 | 700 | 605 | Gelb `#FFE241` |

- **Kopf** über die ganze Breite von Y 0 bis 79. Er bleibt auch bei Ampel, Puls und Torfahrt sichtbar.
- **Spur** je 200 × 400 ab Y 80. Lokale Angaben beziehen sich auf die linke obere Ecke dieser Spur. Zur lokalen X-Position kommt der Wert „X links“, zur lokalen Y-Position kommen 80 Pixel. Bei der Platzierung ändert sich nur die Ziffer. Die Spuren tauschen nie ihre Position.
- **Tor** je 190 × 400. Sein eigener Ursprung liegt im geschlossenen Zustand bei „X Farbleiste und Tor“, Y 80. Die 5 Pixel beiderseits bleiben für die Trennung frei.
- Die drei Bereiche der Spur enden an den Trennlinien bei Y 256 und 368 sowie am unteren Bildrand. Die Trennlinien und das 5 × 5-Punktraster sind bereits im Hintergrund enthalten.
- Von hinten nach vorn liegen Grundfläche, Farbleisten und Rundenfelder, Ziffern mit Lichtschein, Flächenpuls und Tore. Die Startampel ersetzt optisch das gesamte Feld unter dem Kopf. Der Ergebnisbildschirm liegt beim Öffnen bereits hinter den Toren.

## 2 · Materialien und feste Bildteile

Die Dateinamen der folgenden Tabelle gelten relativ zum jeweiligen Theme-Ordner. Alle Grafiken sind eigenständige SVGs. Die angegebenen Zielmaße entsprechen außer bei den LED-Satzzeichen den SVG-Maßen.

| Motiv | Pit Wall LED · `pit-wall-led/` | Shōji · `shoji/` | Bildanker und Größe |
|---|---|---|---|
| Kopf bei Start, Rennen und Ziel | `header.svg` | `header.svg` | 0, 0 · 800 × 80 |
| Kopf im Ergebnis | `header-result.svg` | weiterhin `header.svg` | 0, 0 · 800 × 80 |
| Start, einschließlich Fassungen und Schirmen | `start-frame.svg` | `start-frame.svg` | 0, 80 · 800 × 400 |
| Vier Spuren ab Rennen, auch im Ergebnis | `board.svg` | `board.svg` | 0, 80 · 800 × 400 |
| Einfassung für drei Runden | `lap-housing.svg` | `lap-housing.svg` | lokal 17, 130 · 166 × 35 |
| Tor unter der Beschriftung | `gate.svg` | `gate.svg` | Tor 0, 0 · 190 × 400 |
| Fugen und Schattierung über der Beschriftung | `gate-joints.svg` | `gate-joints.svg` | Tor 0, 0 · 190 × 400 |

**Pit Wall LED** hat eine anthrazitfarbene Metallblende, acht nach innen gerichtete bernsteinfarbene Pfeile je Seite und verschraubte Trennstege. Im Ergebnis ersetzen Schachbrettfelder die Pfeile. Rastergrund `#060809`, Punkte `#24292E`, Kopfschrift `#FFBD40`. Die Ampel hängt an Metallträgern mit Klemmen und Lüftungsschlitzen. Der Querträger unter den Pfeilen bleibt frei von Markierungen. Das Tor besteht aus grauen Metalllamellen.

**Shōji** hat je drei hinterleuchtete Papierpaneele mit dezenten Seigaiha-Wellen neben der Uhr, helle Holzstege und eckigere Rundenfelder. Rastergrund `#121412`, Punkte `#32332D`, Kopfschrift `#FFE5AC`. Die Ampel sitzt in einem verstrebten Holzgerüst auf einer durchgehenden Bambusverkleidung mit Messingecken. Die Wellen gehören ausschließlich auf das Papier. Das Tor besteht aus gebundenen Bambusstäben.

## 3 · Schrift, Farbe und Licht

| Originalschrift in `fonts/` | Verwendung |
|---|---|
| `digit-tech.7.otf` · Digit Tech 7 | Alle LED-Zahlen und der einzelne Platzhalterstrich |
| `BarlowCondensed-Medium.ttf` · 500 | Ergebnislabels, 26 px, Laufweite +0,5 px |
| `BarlowCondensed-Bold.ttf` · 700 | ERGEBNIS, 38 px, Laufweite +2 px |
| `Capture-It.ttf` · Capture it | Gesprühte Ziffern und Rückstand auf den Toren |

Die zugehörigen Hinweise liegen in `barlowcondensed-OFL.txt` und `Capture-It-license.txt`. Digit Tech 7 enthält die Kennzeichnung CC0 in den Schriftmetadaten.

**LED-Satz.** Jede Ziffer sitzt mittig in einer gleich breiten Zelle. Alle Maße in der folgenden Tabelle sind Anteile des jeweiligen Schriftgrads. Die Gesamtbreite ist die Summe der Zellbreiten. Überschreitet sie das in den Layouttabellen genannte Maximum, ist der gesamte Schriftzug einschließlich Zeichen und Abständen nur in der Breite proportional auf dieses Maß gestaucht. Kürzere Werte bleiben in natürlicher Breite zentriert. Die Grundlinie ist unverändert. Kein zusätzlicher Zeichenabstand.

| Zeichen | Zellbreite | Sichtbares Zeichen · Breite × Höhe | Oberkante über Grundlinie |
|---|---:|---|---:|
| 0–9 oder einzelner Strich | 0,625 | Originalglyphe | nach Schrift |
| Punkt · `lane/led-point.svg` | 0,20 | 0,15 × 0,15 | 0,15 |
| Doppelpunkt · `lane/led-colon.svg` | 0,22 | 0,136 × 0,496 | 0,68 |
| Plus · `lane/led-plus.svg` | 0,46 | 0,38 × 0,38 | 0,615 |

Die drei Zeichenmasken sind jeweils in der Zelle zentriert. Die Maße ihrer SVG-Ansichtsfenster (viewBox) entsprechen Tausendsteln des Schriftgrads. Die sichtbaren Größen ergeben sich aus der Tabelle. Ihre Farbe entspricht den Ziffern. Beide Doppelpunktelemente sind quadratisch. Der Punkt hinter der Platzierung sitzt wie der Dezimalpunkt bündig auf der Grundlinie.

**Lichtbild.** Hinter jeder belegten Ziffer schimmert eine deckungsgleiche 8 in derselben Farbe mit 9,5 % Deckkraft und 1,4 px Weichzeichnung. Strich und Satzzeichen haben keine 8. Das leuchtende Zeichen bleibt scharf. Darum liegen zwei gleichfarbige, mittige Lichtscheine ohne Versatz, zuerst 3 px weich bei 55 %, dann 9 px bei 45 % um Zeichen und ersten Schein. Labels, Titel und Symbole haben diesen LED-Schein nicht. Weiß ist `#F4F6FA`, Bernstein `#FFBD40`.

**Zeiten.** Uhr, Gesamtzeit und Rundenzeit zeigen immer eine Minutenstelle, zwei Sekundenstellen und zwei Hundertstel, etwa `0:05.01`, `1:00.00`, `9:59.99`. Rückstände sind positive Sekunden mit Plus und zwei Hundertsteln, etwa `+0.05` bis `+99.99`. Der Rückstand enthält keine Minuten, kein Minuszeichen und keine zusätzliche Null vor einstelligen Sekunden. Bei Platz 1 bleibt der Rückstand vollständig frei.

## 4 · Startampel

Im Kopf steht `0:00.00` bei **400, 66**, Schriftgrad 59, maximale Breite 238, in der Kopffarbe. Unter dem Kopf liegen der Start-Rahmen und fünf analoge, runde Glaslinsen mit konzentrischen Rillen. Keine Schrift unter den Lampen.

Die drei gemeinsamen Zustände heißen `common/lens-off.svg`, `common/lens-red.svg` und `common/lens-green.svg`. Jede Fläche ist 200 × 200 mit transparentem Rand für den Lichtschein. Die fünf **Bildanker** liegen bei X **16, 158, 300, 442, 584** und Y **180**. Die Kreismitten liegen bei X **116, 258, 400, 542, 684** und Y **280**. Der Glasradius beträgt 52 px. Glühkern, Lichtschein und Reflex an der Schirminnenseite sind enthalten. Der Schirm verdeckt keine leuchtende Glasfläche.

| Zeit ab Beginn | Sichtbares Bild |
|---|---|
| 0 ms | Alle fünf Linsen dunkel |
| 550 / 1 450 / 2 350 / 3 250 / 4 150 ms | Je eine weitere rote Linse von links nach rechts. Frühere bleiben rot. |
| 5 050 ms | Alle fünf gleichzeitig grün, sichtbares Startsignal |
| 5 900 ms | Ampel vollständig weg, Rennanzeige sichtbar |

Die Wechsel sind direkt. Die Startsequenz ist für beide Themes identisch.

## 5 · Rennen

Der Kopf zeigt die aktuelle Rennzeit mit demselben Anker und derselben Schrift wie beim Start. Darunter sind keine Textlabels. In allen folgenden Tabellen mit Textangaben ist X lokal die **Mitte** und Y die **Grundlinie**.

| Inhalt | X lokal | Y lokal | Y Bildschirm | Schriftgrad | Max. Breite | Farbe |
|---|---:|---:|---:|---:|---:|---|
| Platz mit Punkt, z. B. 2. | 100 | 112 | 192 | 96 | 148 | Spur |
| Letzte Runde | 100 | 264 | 344 | 60 | 164 | Weiß, persönliche Verbesserung in Bernstein |
| Rückstand | 100 | 371 | 451 | 64 | 164 | Spur |

Vor der ersten gewerteten Runde stehen je ein einzelner Strich bei Platz und Rundenzeit, der Rückstand bleibt leer. Die erste gemessene Zeit ist weiß. Eine neue persönliche Bestzeit ab der zweiten Runde ist allein an der Farbe der letzten Zeit erkennbar. Mehrere Spuren dürfen gleichzeitig eine solche Verbesserung zeigen. Die Krone erscheint erst im Ergebnis.

### Farbleiste und Rundenfelder

Alle folgenden spurspezifischen Grafiken liegen in `lane/`. Weiß in einer Farbmaske bezeichnet die volle Zielfarbe, Transparenz die freie Fläche. Die Glanzauflagen und Schrauben behalten ihre neutralen Schwarz-, Weiß- und Grauwerte. Farbleiste und Glas bleiben getrennt.

| Bildteil | Pit Wall LED | Shōji | Anker lokal · Größe |
|---|---|---|---|
| Spurfarbe, auch im Ergebnis | `band.svg` | `band.svg` | 5, 0 · 190 × 12 |
| Glanz darüber | `steel-band-sheen.svg` | `wood-band-sheen.svg` | 5, 0 · 190 × 12 |
| Vollfläche je Rundenfeld | `steel-lap.svg` | `wood-lap.svg` | X 26, 78 oder 130 · Y 138 · 44 × 19 |
| Laufende Runde | `steel-lap-hatch.svg` | `wood-lap-hatch.svg` | 26, 138 · 148 × 19 |
| Glas über jedem Feld | `steel-lap-glass.svg` | `wood-lap-glass.svg` | wie Vollfläche |

Die Einfassung liegt bei Bildschirm-Y 210, die drei Fenster bei Y 218. Von links nach rechts steht jedes Fenster für eine der drei Runden. Abgeschlossen ist voll in Spurfarbe, aktuell diagonal in Spurfarbe auf dem dunklen Untergrund der Einfassung, ausstehend voll in `#24272A` bei Pit Wall LED oder `#292626` bei Shōji. Die Schraffur enthält alle drei Fenster, damit die Streifenlage stimmt. Nur der 44 × 19 große Ausschnitt des aktuellen Fensters ist sichtbar, ab X 0, 52 oder 104 in der Maske. Die Glasauflage liegt immer oben. Es gibt keine zusätzliche Rundenzahl.

### Flächenpuls

Die einzige Rückmeldung beim regulären Rundendurchlauf ist **Flächenpuls**. Die aktualisierten Werte stehen sofort fest. `lane/lap-pulse.svg` liegt in Spurfarbe lokal bei **5, 0**, Größe **190 × 400**, über allen Inhalten dieser Spur. Die Fläche hellt die darunterliegenden Farben auf wie im Mischmodus „Negativ multiplizieren“ (Screen). Weiß bleibt weiß. Die Maske enthält bereits den Grundanteil von 52 % und die helleren Rasterpunkte. Keine Bewegung, kein Versatz und kein Übergriff auf die Nachbarspur.

Dauer **760 ms**. Die gesamte Kurve hat einen weichen Auslauf mit den Bézier-Kontrollpunkten (0 | 0) und (0,58 | 1). Die Stationen sind auf dem so geformten Verlauf linear verbunden. Die Zeitwerte in der mittleren Zeile sind bereits auf reale Millisekunden umgerechnet.

| Verlauf | Beginn | Hauptimpuls | Senke | Nachglimmen | Ende |
|---|---:|---:|---:|---:|---:|
| Anteil am geformten Verlauf | 0 % | 18 % | 48 % | 65 % | 100 % |
| Zeit ca. | 0 ms | 86 ms | 248 ms | 356 ms | 760 ms |
| Deckkraft der gesamten Maske | 0 % | 56 % | 14 % | 33 % | 0 % |

Jede Spur pulsiert unabhängig. Eine erneute Auslösung derselben Spur beginnt wieder am Anfang. Bei der Zieleinfahrt übernimmt sofort das Tor.

## 6 · Zieleinfahrt und Tore

Die farbige Leiste der ankommenden Spur wird zur bewegten Unterkante. Die übrigen Spuren bleiben unabhängig sichtbar. Während der Schließfahrt bleibt der bisherige Stand in der verdeckten Spur liegen. Der Kopf zeigt weiterhin die Rennzeit.

### Schichten eines Tors von hinten nach vorn

1. **Torfläche** des Themes, `gate.svg`.
2. **Schablone** in Spurfarbe. Beide Zeilen sind nach der sichtbaren Kontur exakt mittig bei Tor-X 95 ausgerichtet. Maximal 160 px sichtbare Breite pro Zeile, bei Bedarf nur horizontal verdichtet. Der Farbnebel ist mittig und weich. Die Kontur der Schrift bleibt sichtbar rau. Bei Shōji kommt hinter die gesamte Schrift ein dunkler Schatten in `#140B00` mit Versatz 1 px nach rechts und unten und 1 px Weichzeichnung, dazu ein mittiger 3-px-Schein in `#241304`.
3. **Lamellenfugen** des Themes, `gate-joints.svg`, deckungsgleich mit der Torfläche. Diese Ebene liegt auch über den Ziffern.
4. **Unterkante** aus `lane/band.svg` in Spurfarbe und `lane/gate-band-glass.svg` in Originalgrau, beide bei Tor-X 0 und Tor-Y 388, Größe 190 × 12. Bei Pit Wall LED zwei zusätzliche `lane/gate-bolt.svg` zu je 8 × 8 bei Tor-X 7 und 175, Tor-Y 390.

| Capture it | X lokal im Tor | Y lokal | Y Bildschirm | Schriftgrad | Laufweite | Farbnebel |
|---|---:|---:|---:|---:|---:|---|
| Endplatz 1 bis 4, ohne Punkt | 95 | 234 | 314 | 214 | 0 | breit, ca. 3,5 px |
| Rückstand außer beim Sieger | 95 | 324 | 404 | 66 | +3 px | fein, ca. 1,5 px |

Die Bildschirmwerte gelten für das geschlossene Tor. Auf dem Siegertor bleibt unter der 1 alles frei. Auch Plus und Punkt der Schablone gehören zur Schrift Capture it.

### Verlauf

Alle Ebenen eines Tors bewegen sich zusammen. Sichtbar bleibt nur der Ausschnitt der eigenen Spur unterhalb der Kopfzeile. Die Position bezeichnet die Oberkante relativ zur geschlossenen Stellung. Dauer der Schließfahrt **1 250 ms**. Die Bézier-Kontrollpunkte des gesamten Verlaufs sind (0,36 | 0,03) und (0,43 | 1).

| Station | Anteil am geformten Verlauf | Zeit ca. | Versatz Y | Unterkante der Farbleiste im Bild |
|---|---:|---:|---:|---:|
| Anfang, nur Farbleiste sichtbar | 0 % | 0 ms | −388 | 92 |
| Anschlag | 90 % | 891 ms | 0 | 480 |
| Rückfederung | 94,5 % | 977 ms | −4 | 476 |
| Ruhe | 100 % | 1 250 ms | 0 | 480 |

Die Unterkante bezeichnet die Grenze hinter der letzten sichtbaren Pixelzeile. **2 900 ms nach der letzten Zieleinfahrt** erscheint die Ergebnisansicht hinter den geschlossenen Toren, einschließlich des neuen Kopfs. Alle vier Tore öffnen gemeinsam in **850 ms** von Versatz 0 bis −400 mit weichem Anlauf und Auslauf, Bézier (0,42 | 0) und (0,58 | 1). Zur Halbzeit sind die oberen 200 px des Spurbereichs noch verdeckt. Am Ende ist die Ergebnisansicht frei.

**Zwischenstand im Hintergrund.** Die Vorlage hat für eine bereits gewertete, vom Tor verdeckte Spur vor dem Ergebnis ein kleines Zielfeld. Darin liegt `lane/finish-checks.svg` in Weiß lokal bei 30, 24 mit 64 × 32. Die Platzierung mit Punkt steht bei 139, 69 in Spurfarbe, Grad 55, maximal 80 breit. Die Gesamtzeit steht bei 100, 147 in Spurfarbe, Grad 52, maximal 164 breit. Die beste Rundenzeit übernimmt die Position der letzten Runde, der Rückstand behält die Rennposition. Das ist kein zusätzlicher Bildschirm und keine Pause vor dem Schließen.

## 7 · Ergebnis

Im Kopf steht **ERGEBNIS** in der jeweiligen Kopffarbe bei Bildschirm-X 400, Grundlinie 54. Die vier Farbleisten und die feste Spurreihenfolge bleiben. Die Rundenfelder entfallen.

| Inhalt | X lokal | Y lokal | Y Bildschirm | Schriftgrad | Max. Breite | Farbe |
|---|---:|---:|---:|---:|---:|---|
| Endplatz mit Punkt | 100 | 69 | 149 | 55 | 80 | Spur |
| GESAMT | 100 | 101 | 181 | 26 | – | Weiß |
| Gesamtzeit | 100 | 160 | 240 | 52 | 164 | Spur |
| BESTE RUNDE | 100 | 211 | 291 | 26 | – | Weiß |
| BESTZEIT, ersetzt BESTE RUNDE | 119 | 211 | 291 | 26 | – | Bernstein |
| Beste Rundenzeit | 100 | 271 | 351 | 54 | 164 | immer Weiß |
| ABSTAND | 100 | 324 | 404 | 26 | – | Weiß |
| Rückstand | 100 | 384 | 464 | 56 | 164 | Spur |

**Absolute Bestzeit.** Genau eine Spur trägt die Beschriftung BESTZEIT mit Krone. Bei Zeitgleichheit trägt in der Vorlage die zuerst erzielte Bestzeit die Krone. `lane/record-crown.svg` steht lokal bei 35, 188, Größe 32 × 25. Die Graustufen der Krone entsprechen dem Goldverlauf von Weiß zu `#FFF1B1`, Grau `#AAAAAA` zu `#FFBF46` und Grau `#555555` zu `#E47B1A`. Die Zahl darunter bleibt weiß.

**Rennsieg.** Auf Platz 1 ersetzt `lane/winner-cup.svg` das gesamte Abstandsfeld einschließlich Label. Anker lokal 60, 312, Größe 80 × 68. Die finale Verkleinerung ist bereits enthalten. Weiß steht für `#FFCA50`, die Griffe in `#F3F3F3` für `#FFBF40`. Keine Ziffer im Pokal. Sieg und absolute Bestzeit sind unabhängig.

## 8 · Vergleichswerte zur Sichtprüfung

Die folgenden Werte bezeichnen drei Momentaufnahmen des gleichen Layouts. Sie sind reine Bildreferenzen. Die Spalten bleiben auch dann an ihrem Platz, wenn die Reihenfolge der Platzierungen wechselt.

| Merkmal | Rot | Grün | Cyan | Gelb |
|---|---|---|---|---|
| Rennen bei 0:10.08 · Platz | 2. | 4. | 1. | 3. |
| Abgeschlossene Runden | 1 | 1 | 2 | 1 |
| Letzte Runde | 0:05.47 | 0:05.89 | 0:04.88 bernsteinfarben | 0:05.60 |
| Rückstand | +0.27 | +0.69 | leer | +0.40 |
| Geschlossene Tore bei 0:17.48 | 2 und +0.05 | 4 und +2.19 | 1 allein | 3 und +1.18 |
| Ergebnis · Platz | 2. | 4. | 1. | 3. |
| Gesamt | 0:15.34 | 0:17.48 | 0:15.29 | 0:16.47 |
| Beste Runde | 0:04.86 mit Krone beim Label | 0:05.56 | 0:04.88 | 0:05.38 |
| Unteres Feld | +0.05 | +2.19 | Pokal | +1.18 |

Bei `0:59.99` und `1:00.00` bleiben die Zellen und Grundlinien unverändert. Auch `9:59.99` und `+99.99` passen in die angegebenen Breiten. In beiden Themes sind alle fünf Ampelmitten sowie die Grundlinien der Zeitangaben und Torziffern deckungsgleich.
