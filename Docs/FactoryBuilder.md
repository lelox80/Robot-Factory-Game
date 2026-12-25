# Factory Builder 0.1

Du baust den Grundriss in Unreal Engine 5.9. Alle Maße in Details sind Zentimeter. Die Vorlage ist unabhängig von THALOS und Workshop.

## Dein erster Durchgang

1. Starte **Factory Builder.cmd** im Projektordner. Die Palette ist auch unter **Tools → Factory Builder → Open builder** erreichbar. Zieh ihren Tab bei Bedarf neben den Outliner.
2. Drücke **Play**. Im ersten Raum gehst du gerade durch die Tür und die Treppe hoch. Vom Steg aus siehst du die Halle. Durch das große Tor auf der rechten Seite gelangst du ins Lager. Mit **F1** und dann **R** kommst du zum Spielstart zurück, mit **Esc** zum Bauen.
3. Speichere vor größeren Umbauten eine eigene Kopie über **File → Save Current Level As**. Öffne sie beim nächsten Mal über **File → Recent Levels**. Der Starter öffnet immer die Vorlage. Die Karte enthält unter **System** die Beleuchtung, den PlayerStart und die Spielhilfen. Behalte diesen Ordner. **Example** enthält die frei veränderbaren Beispiele.
4. Wähle im Outliner **Example → Rooms → 01  Entry**. Mit **South −X** baust du hinter dem Startpunkt einen Nachbarraum. Die beiden Öffnungen passen zusammen. **Ctrl+Z** nimmt den Schritt zurück.
5. Lege für einen frei stehenden Raum die Mitte des Editorbildes auf freie Bodenfläche und drücke **New room**. **Overview** zeigt die Räume im Überblick. Wähle einen Raum an und drücke **F** zum Fokussieren. Das Mausrad zoomt, rechte Maustaste mit WASD bewegt die Kamera.
6. Stelle im Verschieben-Modus **W** die gegenüberliegende Raum-Ecke mit dem Griff **Size** ein. Alternativ in **Details → Room → Size** direkt X, Y, Z setzen. Bei einer Raumgröße von 1200 × 900 × 400 ist der Raum außen 12 × 9 m groß und innen 4 m hoch. Die Grundfläche rastet in 50-cm-Schritten ein. Wände sind 20 cm stark und liegen innen. Die südwestliche Ecke bleibt fest. Nutze **Size** und behalte den Actor-Maßstab 1 bei.
7. Verschiebe **Start** für einen neuen Spieleinstieg mit der Kapsel knapp über dem Boden, ungefähr auf Z = Bodenhöhe + 100. In der Testkarte steckt die Bewegung des Workshop-Workers. **C** schleicht, langes **C** kriecht, **Shift** sprintet, **Space** springt oder klettert, **L** schaltet die Taschenlampe um. Mit **Play From Here** kannst du auch an einer freien Stelle testen.

## Bauregeln

- **Attach room** setzt einen gleich großen Raum an die gewählte Seite. Die Richtungen sind lokal. Nord ist +X, Ost ist +Y. Bei Überlappungen bricht der Befehl ab. Eine Fensterwand vorher ändern.
- **Tools → Factory Builder → Change wall** ändert bei bündig passenden Räumen beide Seiten. **Door** erzeugt 160 × 240 cm lichte Öffnung, **Gate** bis zu 320 × 350 cm, **Window** ein offenes Sichtfenster, **Open** entfernt die Wand, **Wall** schließt sie. Türen sind Durchgänge ohne bewegliche Türblätter.
- Die Räume bleiben einzeln editierbar. Nach manuellem Verschieben oder Vergrößern liegt die Anschlussstelle eventuell anders. Prüfe beide Wände unter **Details → Openings**. Der Offset zählt ab der jeweiligen Wandmitte in Richtung +Y bei Nord/Süd und +X bei Ost/West. Falls ein 12 m breiter Raum mit einem 8 m breiten an derselben Kante beginnt, liegt die Mitte des kleinen Raums 2 m vor der großen Mitte. Stelle am großen Raum −200 cm, am kleinen 0 cm ein.
- **Add stair** beginnt am Treppenfuß und steigt lokal in Richtung +X. Die volle Treppe hat 18 Stufen mit 18 cm Höhe und 30 cm Tiefe sowie 2 m Podest. Die Palette kürzt sie bei knappen Platzverhältnissen. In Details lassen sich Höhe, Tiefe, Anzahl, Breite, Podest und Geländer ändern.
- Wähle die Treppe und drücke **Add walkway**, um den Steg oben anzusetzen. Wähle anschließend im Steg die Komponente **Path** und ziehe die Punkte. **Alt + Ziehen** am Endpunkt verlängert den Pfad. Benutze gerade Stücke und rechte Winkel, bei 2 m Breite mindestens 2 m zwischen zwei Ecken. Die Höhe bestimmt der Actor. Bei Änderungen an der Treppe muss der Steg nachgeführt werden. Stützen und Geländer lassen sich separat einstellen.
- **Browse kit** zeigt alle Einzelteile im Content Browser zum Ziehen ins Level. Die Modelle sind zentriert. Die automatisch aufgebauten Räume und Stege verarbeiten ihre Kollision separat. Mit **Toggle ceiling** und **Toggle light** wechselst du zwischen Übersicht und Raumwirkung.
- Das Einrasten und die Platzprüfung bei Erzeugung ersetzen keinen Rundgang. Prüfe Deckenhöhe, Durchgänge, Geländer und Freiräume im Spiel.

## Neue Modelle anfordern

Wähle einen Raum aus und platziere **Box**, **Tank**, **Crate**, **Machine** oder **Person**. Verschiebe das Objekt, stelle **Size** und **Solid** ein und beschreibe den Wunsch unter **Design Notes**. Der Drehpunkt liegt mittig am Boden. Der Pfeil zeigt die lokale +X-Richtung. Die Referenzperson ist 180 cm groß.

**Requests** zeigt die offenen Objekte der geladenen Karte. **Export JSON** schreibt die aktuelle Liste mit IDs, Abmessungen, Lage und Notizen nach `ProductionContinues/Saved/FactoryBuilder/<Karte>-requests.json`. Es gibt keinen automatischen Upload. Benenne bei Referenzfotos die ID. Entferne nicht benötigte Beispielobjekte in deiner Kopie.

Wähle bei einem fertigen Modell den Platzhalter in der Map und ein Static Mesh im Content Browser. **Use mesh** setzt es an die vorhandene Position. **Fit To Size** passt das Modell an die Abmessungen an und kann die Proportionen ändern. Deaktiviere es für Originalgröße. **Restore proxy** holt den Platzhalter zurück. Der Prototyp verwendet bei Solid eine einfache Quaderkollision. Für Maschinen mit beweglichen Teilen oder betretbare Innenräume folgt eine eigene Integration.

## Blender und Reimport

Öffne `AssetKits/Architecture01.blend`. Jedes Teil ist als eigenes Objekt bearbeitbar. Die Übersichtsanordnung bestimmt nicht die Position im Level. Bearbeite die Geometrie im Edit Mode. Behalte die lokalen Mittelpunkte, Achsen, Namen und den gemeinsamen Texturatlas bei. Sichere eine Kopie vor größeren Änderungen. Änderungen am gemeinsamen Modell betreffen alle Stellen, an denen es verwendet wird.

Für einen direkten Austausch müssen die Außenmaße erhalten bleiben. Der Export prüft das Blender-Objekt gegen seine benutzerdefinierte Eigenschaft `size_cm`. Neue Abmessungen brauchen eine aktualisierte `size_cm`, bei `Gate` und `Window` auch passende Kollisionsboxen in `Tools/Architecture01Export.py`. Prüfe bei geänderten Modulmaßen außerdem die Anschlüsse in Unreal.

Die Befehle laufen im Projektordner bei geschlossenem Unreal Editor. Das Beispiel exportiert nur zwei Teile. Für das komplette Kit den Zusatz `-- Wall Floor` weglassen.

```powershell
blender -b AssetKits/Architecture01.blend --python-exit-code 1 -P Tools/Architecture01Export.py -- Wall Floor
$engine = "$env:USERPROFILE\Epic Games\UE_5.9\Engine"
$project = (Resolve-Path ProductionContinues/ProductionContinues.uproject).Path
$script = (Resolve-Path Tools/Architecture01Import.py).Path
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$script" -unattended -nullrhi -nosound -nop4
```

Prüfe Exitcode und `ARCHITECTURE 01 PASSED`. Die Importdaten sind unter `Saved/Architecture01` lokal reproduzierbar. Das Skript `BuildFactoryBlockout.py` dient ausschließlich der ersten Vorlagenerstellung und verweigert das Überschreiben einer vorhandenen Karte.
