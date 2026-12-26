# Factory Builder 0.3

## Zwei Wege durch die Pressenhalle

Starte **Factory Builder.cmd → Plans → Loop study → Walk**. Lauf vom Pumpenraum geradeaus durch die beiden nördlichen Türen zum Leitstand. Dreh dich beim Pult um. Stell dir vor, dass der direkte Weg gesperrt ist. Findest du die Südtür und kommst du hinter der Presse über den versetzten Weg zurück? Verschiebe eine der beiden Sichtblenden und spiele die Runde erneut. Verändere jeweils nur eine Sache. Der Grundriss ist eine Übung ohne Gegner, Schaltlogik oder geskriptete Ereignisse.

## Schneller entwerfen

1. **Access → Route vents**. Klick auf den Start, dann auf das Ziel. Der Builder sucht rechtwinklige Verbindungen und bei Bedarf einen Umweg um ein Hindernis. Weitere Klicks verlängern die Strecke. **New branch** drücken und auf einem Verlauf neu anfangen. Für einen Höhenwechsel zwischen den Klicks die Etage oder **Sill height** ändern. An geraden, achsenparallelen Wänden entstehen die Durchbrüche automatisch. Komplexe Umwege in Abschnitten zeichnen. Steigkanäle verbinden die Öffnungen baulich. Für kletterbaren Zugang eine Leiter mit Ausstieg vorsehen.
2. **3D → Access → Ladder**. In der Nähe einer passenden Wand klicken. Einen **Walkway** oben auf Höhe des Ausstiegs platzieren. Die Öffnung für die Leiter entsteht am Steg. Im Rundgang greift **E** die Leiter oder lässt los, **W** und **S** steigen auf und ab. Loslassen der Richtung hält die Figur auf der Leiter. Ohne freie Landung hält sie vor dem Ausstieg. Die eigene Kletteranimation ist noch offen.
3. **Polygon room**. Die Ecken der Reihe nach setzen und mit **Enter** oder Klick auf die erste Ecke schließen. **Backspace** entfernt den letzten Punkt. **L room** und **U room** legen fertige Grundformen neben dem Entwurf an. Eckpunkte in der Draufsicht ziehen, in 3D mit **H** die Höhe bestimmen. Schräge Wände sind möglich. Plane gerade X- oder Y-Abschnitte für Türen, Fenster und Anbauteile ein. **Split**, **Merge** und **Attach** gelten für Rechtecke.
4. **Dock on** richtet benachbarte Räume, Stege, Treppen und Bandenden im Abstand bis 35 cm aus. **Alt** beim Ziehen setzt diese Korrektur aus. Bei der Kanalplanung schaltet **Dock off** das Einrasten am Netz aus.
5. Mit **Strg + Klick** mehrere Objekte auswählen. **Strg+A** wählt die aktive Etage samt gruppierten Teilen anderer Etagen. **Strg+G** verbindet die Auswahl dauerhaft, **Strg+Umschalt+G** löst sie. Gemeinsam ziehen, mit **Strg+D** kopieren, mit **R** drehen oder mit **Mirror** spiegeln. Pfeiltasten verschieben um einen Rasterschritt, mit **Umschalt** um 10 cm. **Strg+Z** nimmt die ganze Aktion zurück.

**Plans → Restore before reset** holt den letzten nicht leeren Arbeitsstand vor Blank plan, Foundry example oder Loop study zurück. Für mehrere Versionen eigene Plannamen verwenden.

## Ein Rundgang in zwei Minuten

Starte **Factory Builder.cmd**. Beim ersten Start erscheint der Grundriss von **Foundry**. Später öffnet sich die letzte automatisch gesicherte Arbeitsfassung. **Plans → Foundry example** lädt das Beispiel erneut. Sichere deinen eigenen Plan vorher unter einem Namen.

1. **Walk** erzeugt ein begehbares Gebäude in einer unbenannten Arbeitskarte. Die Vorlage FactoryBlockout und die Spielkarten bleiben erhalten.
2. Durch das Tor geht es in die Werkstatt. Rechts liegt der Abgang zum Pumpenraum und zum Wartungsgang. Links geht es auf die erste Etage. Durch die Tür gelangst du auf die Galerie der Pressenhalle. Zurück im Kontrollraum führt die nächste Treppe hinauf zur Brücke.
3. Jeder **Walk** startet mit **God mode**. Du kannst unbegrenzt sprinten und bist vor Schaden geschützt. **F1 → Builder → G** schaltet die normalen Regeln ein oder den Schutz wieder an. **R** bringt dich zum Start und behält die Einstellung bei. **F1** schließt das Menü, **Esc** beendet den Spieltest.

## Direkt in 3D bauen

- **Plan** und **3D** über der Zeichenfläche zeigen denselben Entwurf. Nach einem Klick in die Zeichenfläche wechselt **Tab** zwischen den Ansichten. **Build 3D** erzeugt dagegen die Arbeitskarte im Unreal-Viewport. Über **Tools → Factory Studio** kommst du zurück.
- In **3D** mit der rechten Maustaste ziehen, um das Gebäude zu drehen und zu kippen. Mit gedrücktem Mausrad oder Umschalt + rechter Maustaste verschieben. Am Zeiger zoomen mit dem Mausrad. **F** passt das Gebäude ins Bild ein.
- Wähle oben dein Geschoss. Mit **All** siehst du die anderen Ebenen blasser. Ein Klick wechselt auf **Solo** und blendet sie aus. Bearbeitet wird das aktive Geschoss.
- Unter **Select & move** einen Raum oder Schacht anklicken. Den orangefarbenen **H**-Griff hoch oder herunter ziehen, um die Höhe in 25-cm-Schritten zu ändern. Ziehe am unteren Quadrat für die Grundfläche. Mit **Shaft** zeichnest du einen neuen Schacht auf der aktiven Ebene.
- Mit **Door** auf eine Wand klicken. Unter **Select & move** Türen, Tore und Fenster entlang ihrer Wand verschieben. **Strg+Z** macht die letzte Änderung auch nach einem Ansichtswechsel rückgängig.

## Lüftung und Leitern an der Wand

1. **3D → Access → Crawl vent** wählen. Auf die Wand eines Raums oder auf eine **Interior wall** zeigen. Das blaue Rechteck **CUT** markiert die Öffnung. Klicken setzt den Kanal, Ziehen von der Wand in den Raum bestimmt seine Länge. Auf gemeinsamen Wänden öffnet sich auch die andere Wandhälfte.
2. Mit **Select & move** den Kanal an der Wand verschieben. Am Griff **Sill** die Unterkante über dem aktiven Geschoss in 25-cm-Schritten einstellen. Für genaue Werte rechts **Sill height** in Metern eingeben. Für einen bodennahen Kriechweg auf 0 stellen. **R** oder **Flip side** dreht den Kanal bei genügend Platz auf die Gegenseite.
3. **Detach** schließt den Durchbruch und setzt den Kanal auf den Boden. **Umschalt** beim Platzieren hält ihn frei, beim Verschieben löst sie die Verbindung. Auch Löschen schließt das Loch. Die Anzeige **Free placement** bedeutet, dass es keinen Durchbruch gibt. Frei gesetzte Kanäle können in 3D an eine Wand gezogen werden.
4. **Ladder** rastet mit **SNAP** an der Wand ein. Zum Klettern in Walk mit **E** greifen und mit **W/S** bewegen. **Shaft** ist das separate Werkzeug für senkrechte Durchbrüche in Geschossdecken. Die Routenprüfung zählt weiterhin Türen und Treppen. Prüfe Kriechwege im Spiel selbst.

## Steuerung und Materialvorschau

- **Controls** öffnet die 3D-Maussteuerung. Unter **Orbit** und **Pan** sind beide Achsen getrennt umkehrbar. **Zoom → Invert wheel** kehrt das Mausrad um. Die drei Geschwindigkeiten reichen von 25 bis 200 Prozent. **Reset** stellt die ursprünglichen Werte wieder her. Die Kameraeinstellungen liegen unabhängig vom Entwurf in `Saved/FactoryBuilder/Controls.ini`. Das Zeichnen bleibt an den Mauszeiger gebunden.
- **Walk** und **Build 3D** verwenden die verwitterten Oberflächen des Spiels auf separaten Bauteilvarianten in `Kits/MillWear`. Die Linienansicht bleibt schlicht. Für einen Neuimport zuerst `Tools/MillWearExport.py` mit der vorhandenen Architecture01-Blenderdatei ausführen, anschließend `Tools/MillWearImport.py` als Unreal-Python-Skript.
- Der Builder liest bisherige Pläne in den Formaten 2 und 3 ein und speichert mit Format 4. Alte Wandbefestigungen bleiben erhalten. Für eine Rückkehr zum alten Editor den ursprünglichen benannten Plan behalten und neue Entwürfe unter anderem Namen speichern.

## Eine eigene Fabrik zeichnen

- **Plans → Blank plan** öffnet die freie Zeichenfläche. Rechts- oder Mittelklick und Ziehen verschiebt den Plan. Das Mausrad zoomt am Zeiger. **F** zeigt das gesamte Gebäude. Nach dem Wechsel aus einem Textfeld einmal in den Plan klicken.
- **Draw room** wählen und zwei Ecken aufziehen. Ein Klick setzt die Standardgröße. Wände oder Eckgriffe ziehen. Alle Zahlen rechts sind Meter, das Raster ist in Zentimetern beschriftet. **H** über dem ausgewählten Raum nach oben ziehen. Die Höhe schließt die 20 cm starke Deckenplatte ein. Auf den Geschossen dazwischen bleibt die Halle frei.
- **Stack above roof** setzt eine weitere Raumzelle genau auf das Dach. **+ Floor** und **- Floor** ergänzen Arbeitsebenen in 4-m-Schritten. **Go / add** legt eine beliebige Höhenlage in Metern an, auch unter null. **Ghost** zeigt benachbarte Etagen als Orientierung. Der Schnitt rechts verläuft durch die Mitte der Auswahl. **Roofs off** lässt die obersten Decken beim nächsten Aufbau weg.
- **Attach** schließt einen Raum mit Durchgang an der gewählten Seite an. N liegt im Plan oben, E rechts. Alternativ bündig anzeichnen und **Door**, **Industrial gate** oder **Window** auf die gemeinsame Linie setzen. Eine Öffnung mit der Maus verschieben. Bei einem Konflikt mit einer Ecke, einer Decke oder dem Nachbarraum bleibt der letzte gültige Stand bestehen. Gebundene Räume bei Bedarf zuerst durch Entfernen der Öffnung lösen. **Open full span** öffnet den gemeinsamen Wandabschnitt bis auf die Eckpfosten. Mit mehreren Rechtecken entstehen verwinkelte Räume.
- **Split X/Y** teilt mittig am Raster. **Merge** verbindet den ersten passenden Nachbarn mit voller gemeinsamer Kante und gleicher Höhe. **Mirror** spiegelt die Einrichtung horizontal. **Copy** kopiert Raum und Einrichtung nach rechts, ohne Türverbindungen und Startpunkt. Verschieben trägt die enthaltene Einrichtung auf der Grundebene mit. Größenänderungen lassen die Objekte stehen. **Remove** entfernt nur die Auswahl.
- **Stairs** vom Fuß bis zum Ende des oberen Podests ziehen. Ein Klick berechnet eine Standardlänge. Der Pfeil zeigt bergauf. Für 4 m Höhe mindestens 7,10 m Länge einschließlich 1,50 m Podest einplanen. Den oberen Raum oder **Walkway** auf der Zielhöhe anlegen. **Shaft** spart obere Böden aus. Geländer an offenen Kanten, Kopffreiheit und Absturzgefahr selbst prüfen.
- Über die Suche findest du acht Raumvorlagen und 48 skalierbare Objekttypen. Für eine Vorlage den Startpunkt anklicken. Einrichtungsgegenstände bleiben einzeln editierbar. Probiere **Press hall**, **Quality control**, **Vent**, **Tunnel**, **Belt** und **Rack**. Mit **R** drehen, **Ctrl+D** kopieren, **Delete** löschen, **Esc** abbrechen und **Ctrl+Z/Y** rückgängig machen oder wiederholen. Die Anlagen sind statisch. Der Entwurf simuliert keine Produktionsabläufe.
- **Player start** auf freie Bodenfläche setzen. **Validate** sucht unter anderem nach fehlenden Routen über Türen und Treppen. Die Liste ist anklickbar. Sie ersetzt keine Kollisions- oder Navigationsprüfung im Spiel. Eine Tür in der Höhe benötigt auf beiden Seiten begehbaren Boden. **Walk** testet den aktuellen Entwurf.

## Speichern

**Plans → Save named plan** legt eine lokale JSON-Datei unter `ProductionContinues/Saved/FactoryBuilder/Plans` ab. Beim Überschreiben bleibt eine vorherige Fassung als **Restore prior copy** erhalten. Die Arbeitsfassung liegt separat in `_Recovery.json`. Diese Dateien liegen außerhalb von Git. Wichtige Pläne zusätzlich sichern, auch vor der Bereinigung von Saved. Rückgängig-Schritte gelten für die laufende Sitzung.

Die Linienansicht **3D** bearbeitet den Grundriss direkt. **Build 3D** erzeugt daraus einen Actor in der Unreal-Arbeitskarte und ersetzt ihn beim nächsten Aufbau. **File → Save Current Level As** speichert eine eigene Unreal-Karte. Zusätzliche Detailarbeit separat sichern. Der Editor liest manuelle Änderungen im Unreal-Viewport nicht zurück in den Grundriss. Zur Vorschau aus einer anderen Karte zunächst speichern und die unveränderte Vorlage FactoryBlockout öffnen.

## Automatischer Test

Bei geschlossenem Editor den Editor wie im README bauen. Für eine eigene Testsitzung `UnrealEditor.exe` mit der Projektdatei und `/Game/FactoryBlockout -MillChecks -dx11 -nosplash -unattended -NoSound` starten. Dieser Modus legt Aufnahmen in Saved ab, testet einen temporären Plan, die Zeichenfläche, die Gebäudekollision und den Rundgang und beendet die Testsitzung. Exitcode 0 sowie `Mill canvas gestures PASSED`, `Mill orbit gestures PASSED`, `MillChecks PASSED`, `MillDuctChecks PASSED`, `MillLayoutChecks PASSED` und `Factory Studio integration PASSED` prüfen. Mit zusätzlichem `-MillLoop` läuft die Spielfigur stattdessen den offenen und den verdeckten Weg durch die Pressenhalle jeweils in beiden Richtungen.

## Bisherige Palette 0.1

Für ältere Karten bleibt **Tools → Factory Builder → Open builder** erhalten. Die beiden Werkzeuge haben getrennte Datenmodelle. Bestehende 0.1-Karten werden nicht automatisch konvertiert. Die folgenden Abschnitte betreffen nur die alte Palette.

Du baust den Grundriss in Unreal Engine 5.9. Alle Maße in Details sind Zentimeter. Die Vorlage ist unabhängig von THALOS und Workshop.

## Dein erster Durchgang

1. Öffne FactoryBlockout in Unreal und wähle **Tools → Factory Builder → Open builder**. Zieh den Tab bei Bedarf neben den Outliner.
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
