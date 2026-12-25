# Production Continues

Bei jeder neuen Spielfunktion prüfen, welche Anzeige, Testaktion oder Umschaltoption das Testen erleichtert. Sinnvolle Debug-Funktionen direkt mit der Spielfunktion einbauen und im passenden Bereich des F1-Menüs einsortieren. Die Navigation per Pfeiltasten und bestehende Tastenkürzel erhalten. Neue Testanzeigen standardmäßig deaktivieren und im Spiel prüfen.

Assets modular bauen. Vor dem Modellieren die bestehenden Kits in `AssetKits` und `ProductionContinues/Content/Kits` prüfen, passende Module wiederverwenden und die Kits schrittweise erweitern. Wiederkehrende Bauteile mit einheitlichen Anschlussmaßen und sinnvollen Drehpunkten anlegen. Die Spielwelt in Unreal zusammensetzen.

Langfristige Wartbarkeit bei jeder Erweiterung berücksichtigen. Gemeinsame Spielmechaniken in wiederverwendbaren C++-Laufzeitsystemen pflegen. Python für Editorwerkzeuge einsetzen. Bestehende Spielabläufe, Bedienung und Assets erhalten. Bei Änderungen an der Laufzeit die betroffenen Karten und den Windows-Build prüfen und die Regressionstests bei Bedarf ergänzen.

## Prüfraum zuerst

Jede neue Spielmechanik zuerst im Prüfraum (Workshop) entwickeln, spielbar machen und testen. Den normalen Ablauf, Fehlversuche, Zurücksetzen und Wechselwirkungen mit bisherigen Mechaniken prüfen. Sinnvolle Tests in FactorySmokeTest ergänzen. Erst nach erfolgreichem Prüfraumtest die Funktion in THALOS einbinden und dort im Kontext der Hauptmap nochmals prüfen. Dieselbe Implementierung in beiden Karten nutzen. Testaufbauten und besondere Inszenierungen bleiben in ihrer jeweiligen Karte.

Mechaniken über platzierbare Objekte, Komponenten, Anker und konfigurierbare Daten anbinden. Weltkoordinaten, Objektzahlen und kartenabhängige Abläufe aus gemeinsamem Code heraushalten. Die Testhalle mit modularen Stationen, kurzen Wegen und direkt anwählbaren F1-Einstiegen weiterentwickeln.

## Langfristige Projektprüfung

Bei jeder Änderung prüfen, wie die Lösung bei mehr Räumen, gestreamten Bereichen, Gegnern und Interaktionen funktioniert. Aufwand für Erweiterungen, Performance, Tests und Wartung mitbewerten. Annahmen bei neuen Erkenntnissen revidieren.

Regelmäßig, insbesondere nach größeren Meilensteinen, vor neuen Systemen und bei wiederkehrenden Problemen, den gesamten Projektstand überprüfen. Spielrichtung und Horrorwirkung, Workflow, Architektur, Datenhaltung, Asset-Kits, Level-Streaming, Leistungsbudget und Build-Zuverlässigkeit gemeinsam betrachten. Auch etablierte Entscheidungen hinterfragen. Konkrete Risiken, beobachtete Ursachen, mögliche systemische oder technische Verbesserungen und deren Aufwand proaktiv ansprechen. Größere Richtungswechsel vor der Umsetzung abstimmen.

## Studio HQ

Bei substanzieller Spielentwicklung meldet sich jeder Codex-Agent einmal pro Auftrag über das Plugin „Studio HQ“ mit `check_in` an. Bei allen Aufrufen `project="THALOS One"` und denselben eindeutigen Agentennamen verwenden. Rolle, Abteilung und bekanntes Modell angeben. Bestehende Aufgaben per `task_id` übernehmen, neue per `assignment` kurz benennen. Die zurückgegebene Aufgabenliste nutzen. `assignments` nur bei Bedarf für Aufträge oder Antworten abrufen.

`report` nur bei wichtigen Meilensteinen, Blockaden, fehlgeschlagenen Builds, Entscheidungsbedarf, Review und Abschluss aufrufen. Aufgaben-ID, tatsächlichen Status und ein kurzes Ergebnis angeben. Für Builds und Entscheidungen `attention="build"` bzw. `attention="decision"` setzen. Beim Abschluss `status="completed"` melden. Keine regelmäßigen Meldungen, erfundenen Daten, Geheimnisse oder Rohprotokolle senden. Fehlt das Plugin, weiterarbeiten und die Lücke einmal erwähnen. Codex koordiniert die Agenten.
