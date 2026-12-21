# Blop Notes — Roadmap bis First Release

Stand: 21. Dezember 2026 (Nachtarbeit)  
Ziel: First Release im März 2027, rechtzeitig zum Sommersemester.  
Produkt: Blop Notes, die Qt-Notiz-App. Nicht Blop Study.

Release-Branch für diese Arbeit: `release/notes-v1`.  
`release/v1` bleibt der Study-Zweig und wird von der Notes-Arbeit nicht beschrieben.

## First Release — Schnitt (hart)

Muss sitzen:

- Stift
- Radiergummi
- Lasso / Auswahl, inklusive Verschieben, Skalieren, Löschen und Undo
- Notizen lokal anlegen, öffnen, speichern
- Notizarten klar erkennbar: **A4-Notiz**, **Struktur-Notiz**, **Freitext-Notiz**

Später (nicht First-Release-Muss):

- Textfelder einfügen und feintunen
- Cloud-Sichtcheck
- Blop-Study-Anbindung (Senden/Bearbeiten) — anderer Strang

Nicht im First Release:

- Mathe-Tool
- Stromlaufplan-Tool
- Graph-Tool
- Import aus GoodNotes, OneNote und Samsung Notes

MINT-Werkzeuge (Formel, Koordinaten, Graph, ET-Symbole) sind standardmäßig aus. Der Schalter „MINT-Werkzeuge“ in Seite & Notiz bleibt für später.

## Notizarten

| Name | Dialog-Label | Was man sieht |
| --- | --- | --- |
| A4-Notiz | A4-Notiz | Klassische DIN-A4-Papierseiten |
| Struktur-Notiz | Struktur | Blöcke, Listen, Embeds im Sheet |
| Freitext-Notiz | Freitext | Endlose Zeichenfläche |

## Direkt nach dem First Release

Auf einer Stufe:

1. Import aus GoodNotes, OneNote und Samsung Notes  
2. Mathe-Tool  

Danach: Stromlaufplan-Tool, Graph-Tool. Dann Textfelder-/Cloud-/Study-Feinschliff falls noch offen.

## Bis März 2027

1. Lasso: Stift/Tablet, Freihand, Mehrfachauswahl, Skalieren, Löschen, Undo, kein Verschwinden.
2. Radierer Pixel/Objekt abnehmen.
3. Stift Farbe/Stärke bedienbar halten.
4. Notizarten-Erkennbarkeit und Chrome (Escape, Schließen, 40 dp), soweit der Kern stört.
5. Release-Check Desktop; Android nur falls First Release Android einschließt.
