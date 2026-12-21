# Blop Notes — Roadmap bis First Release

Stand: 21. Dezember 2026  
Ziel: First Release im März 2027, rechtzeitig zum Sommersemester.  
Produkt: Blop Notes, die Qt-Notiz-App. Nicht Blop Study.

Release-Branch für diese Arbeit: `release/notes-v1`.  
`release/v1` bleibt der Study-Zweig und wird von der Notes-Arbeit nicht beschrieben.

## First Release — Schnitt

Muss sitzen:

- Stift
- Radiergummi
- Lasso / Auswahl, inklusive Verschieben, Skalieren und Löschen
- Notizen lokal anlegen, öffnen, speichern
- Textfelder einfügen und wiederfinden
- Cloud, soweit schon eingebettet
- Blop-Study-Anbindung: Notiz von Blop nach Study schicken und dort bearbeiten. Daran arbeitet ein anderer Strang. Notes liefert die sichtbare Einstiegsstelle, überschreibt die Study-Arbeit aber nicht.

Nicht im First Release:

- Mathe-Tool
- Stromlaufplan-Tool
- Graph-Tool
- Import aus GoodNotes, OneNote und Samsung Notes

MINT-Werkzeuge (Formel, Koordinaten, Graph, ET-Symbole) sind standardmäßig aus. Der Schalter „MINT-Werkzeuge“ in Seite & Notiz bleibt für später.

## Direkt nach dem First Release

Auf einer Stufe, unmittelbar nach dem First Release:

1. Import aus GoodNotes, OneNote und Samsung Notes
2. Mathe-Tool

Danach, nicht vorher:

- Stromlaufplan-Tool
- Graph-Tool

## Stand am 21. Dezember 2026

| Bereich | Stand |
| --- | --- |
| Stift | Zeichnet, speichert, nach Neustart wieder da |
| Radiergummi | Schneidet Striche, Lücke bleibt nach Neustart |
| Lasso | Auswahl ging schon. Verschieben ging nicht. Auf `release/notes-v1` verschiebt die Auswahl wieder und der neue Ort bleibt nach Neustart |
| Textfeld | Werkzeug war nur über Mehr oder Taste T erreichbar, Taste T griff in der Sitzung nicht. Text steht jetzt in der Notizleiste und lässt sich einfügen |
| Study | Einstellungen zeigen „Nicht angemeldet — Notizen teilen braucht Study“. Moduswechsel Notizen/Study ist sichtbar. Senden und Bearbeiten in Study ist in dieser Notes-Runde nicht durchgespielt |
| Cloud | Navigation vorhanden. Die Cloud-Seite selbst wurde in dieser Runde nicht zuverlässig geöffnet |
| Import | Kein Einstieg für GoodNotes, OneNote oder Samsung Notes |

## Bis März 2027

1. Lasso weiter feintunen: Freihand, Mehrfachauswahl, dünne Striche, Stift statt Maus, Rückgängig nach Verschieben.
2. Textfelder: Breite, Überlappung mit Strichen, Bearbeiten per Doppelklick, Speichern.
3. Trefferflächen unter 40 dp in Notiz, Neue Notiz und Seite & Notiz nachziehen, wo sie noch klein sind.
4. Study-Anbindung sichtbar abnehmen, sobald der andere Strang den Sende-Weg liefert.
5. Cloud-Seite und Teilen einmal als Nutzer durchgehen.
6. Release-Check: Stift, Radiergummi, Lasso auf Desktop, danach Android falls der Build steht.
