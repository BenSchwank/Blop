# Blop Werkzeug-Inventar und Verbesserungsworkflow

Quellen: [`ToolMode.h`](../src/core/ToolMode.h), [`MainWindow::setupTools`](../src/ui/mainwindow.cpp), [`tools/`](../tools/), [`tooloptionsstrip.cpp`](../src/ui/tooloptionsstrip.cpp), [`moderntoolbar.cpp`](../src/ui/moderntoolbar.cpp).

## Inventar (Stand Code)

| UI | Mode | Klasse | Status | Persistenz A4 | Chrome/Strip | Bekannte Lücken |
|---|---|---|---|---|---|---|
| Stift | Pen | `PenTool` | Voll | Ja (Strokes harvest; `ps` für Dash/Dot) | Farbe, Dicke-Overlay, Druck; Hold Linie/Form ehrlich | Dash/Dot + Hold OK (Studio/Panel/Flyout) |
| Bleistift | Pencil | `PencilTool` | Voll | Ja | Farbe, Dicke, Textur, Härte | Hold-Config verdrahtet (P0 Inventory-Pass) |
| Marker | Highlighter | `HighlighterTool` | Voll | Ja | Farbe, Dicke, Gerade | Hold-Config verdrahtet (P0 Inventory-Pass) |
| Radierer | Eraser | `EraserTool` | Voll | `contentModified` → `scheduleStrokeSync`; filled-Pfade (`fp`+OddEvenFill) | Pixel/Objekt, Breite, Tinte behalten | Livesmoke Reload: Pixel-Löcher bleiben (JSON `f=true` + UI) |
| Auswahl | Lasso | `LassoTool` | Voll (Auswahl) | Duplizieren via harvest (`shape`/`fc`/`ps`) + Text/Sticky/Image/Graph; Move+TransformOverlay | Freihand/Rechteck; Ctrl+D/C/X | Multi: Delete/Dup expandiert Group; Page-Parent via `pageAt`; Livesmoke Mehrfach OK |
| Lineal | Ruler | `RulerTool` | Voll | Ja (`note.ruler`: pos/rot/`compass`/w/h) | Lineal/Geodreieck-Chips + Einrasten | Größe bleibt bei Snap/ensureRulerExists; Modus-Wechsel setzt Default-Größe |
| Bild | Image | `ImageTool` | Voll | Ja (`harvestImageItemsToNote`; Pose aus Matrix nach bakeTransform) | Opacity (Auswahl+Insert) | Zuschneiden clippt Pixmap; Opacity auf Selection |
| Formen | Shape | `ShapeTool` | Voll | Ja (`shape`-Stroke: `fp`-Elemente + `ps`/`fc` in JSON) | Viele Shape-Kinds | Livesmoke: Kinds + Gestrichelt (`ps=2`) + Fill (`fc`) nach Reload |
| Notiz | StickyNote | `StickyNoteTool` | Voll | Ja (`stickies`; w/h/rot aus Matrix nach bake) | Farbe, Größe | Transform → rect + `rot` JSON; Livesmoke `rot=35` Reload OK |
| Text | Text | `TextTool` + WordText | Voll (Word-Frames) | Ja (html/freeMove; Tabellen in HTML) | Font, Größe, F/K/U, Align, Listen, Tabelle | Strip „Tabelle“ + Ctrl+Shift+T + Kontextmenü; Zeile/Spalte anhängen |
| Hand | Hand | `HandTool` | Voll | N/A (Pan) | Hinweis | View pannt; Tool gibt false zurück |
| Formel | Formula | `FormulaTool` | Voll | Graph via `syncGraphItemsToNote` (ohne Live-Preview) | ehrlicher Hinweis | OCR local-first + ↻-Vorschläge; Commit auto Roots/Extrema; Analyse-Menü checkable |
| Molekül | Molecule | `MoleculeTool` | Stub | Nein | Stub-Hinweis | **Nicht in `setupTools` registriert**; Toolbar hidden (bewusst) |
| Bemaßung | Dimension | `DimensionTool` | Voll | Ja (`shape`-Stroke, Label+Hatch im Pfad gebacken) | Kind-Chips + Maßstab; Fläche-Hinweis | Fläche = N-Eck + diagonale Hatch + `A=… u²`; Schließen am Start/Doppelklick |
| Laser | Laser | `LaserTool` | Voll (ephemer) | Absichtlich nie | default | Overlay-Fade; kein Undo |

Zusätzlich: Graph-UI (`GraphCanvasItem`, Formelzonen) hängt an Formula/Shape; Math unter [`tools/math/`](../tools/math/).

## Prioritätsqueue

1. ~~Eraser-Persistenz~~ ✅ (`contentModified`→`scheduleStrokeSync`)  
2. ~~Shape-Persistenz~~ ✅ (`Stroke::shape` + fillColor/penStyle, `fp`-Serialisierung)  
3. ~~Formula Strip/Toolbar-Wahrheit~~ ✅ (Rail-Button, ehrlicher Strip, Panel-Titel)  
4. ~~Dimension Persistenz + Strip~~ ✅ (`shape_item`-Harvest, Label gebacken, Multi-Click fix)  
5. ~~Molecule registrieren oder UI entfernen~~ ✅ (bleibt Stub, überall ehrlich versteckt)  
6. ~~Ruler Persistenz-Audit~~ ✅ (`RulerItem::changed` → `syncStrokesToNote` → `note.ruler`)  

### Inventory-Pass (Funktionen, schwächstes zuerst)

1. ~~Ink Hold-Config ehrlich~~ ✅ (`AbstractStrokeTool`: `holdEnable*` + `holdStillDelayMs` + `holdShapeSensitivity`; Linie bleibt offen; Test `inkHoldDisabledKeepsFreehand`)  
2. ~~Eraser Reload-Smoke~~ ✅ Pixel-Löcher bleiben nach Speichern/Relaunch (`f`+`fp` in `.bnote`; UI-Zoom). Hole-Roundtrip-Test in `tst_core`. Objekt-Modus Strip vorhanden (Pixel/Objekt); Delete-Pfad = `contentModified`→sync  

3. ~~Shape Rundtrip~~ ✅ Livesmoke: Rechteck/Ellipse/Linie; Gestrichelt zeichnen+JSON `ps=2`+Reload; Fill `fc` hydrate (Unit `note_roundTripKeepsShapeFillDashAndPath`)  
4. ~~Lasso Nachbearbeitung~~ ✅ Duplicate nutzt `cloneHarvestedStroke` (behält `shape`/`fc`/`ps`); Ctrl+D; Livesmoke: rotes Fill-Rechteck dupliziert → JSON `fc×2`; TransformOverlay+Move  
5. ~~**Dimension Fläche**~~ ✅ N-Eck (schließen am Start/Doppelklick), diagonale Hatch im Pfad, Label `A=… u²`, Strip-Hinweis; Livesmoke: Preview-Hatch sichtbar  
6. ~~**Text Styles**~~ ✅ Config→`applyNewFrameStyle` + Strip F/K/U/Align/Listen + Ctrl+B/I/U/L/E/R in `WordText::handleKey`; HTML-Persistenz  
6b. ~~**Text-Tabellen**~~ ✅ `insertTable`/`addTableRow`/`addTableColumn`; Strip-Chip; Ctrl+Shift+T; Kontextmenü; HTML-Rundtrip-Test `textHtml_roundTripKeepsTable`  
7. ~~Formula/Molecule Caps~~ ✅ Formula: Strip-Hinweis + Graph-Panel; Molecule: Stub, `btnMolecule` hidden, Picker „folgt später“, nicht in `setupTools` — kein Feature-Creep  
8. ~~**Lasso Image-Duplicate**~~ ✅ `duplicateSelection` klont `image_item` (Pos+20, Opacity/Rotation/Pixels) → `harvestImageItemsToNote`; Test `image_offsetCloneKeepsPixels`  
9. ~~**Geodreieck Persistenz**~~ ✅ `setConfig` behält Größe außer bei Modus-Wechsel; Restore sync't `ToolManager.compassMode`; Strip-Chips Lineal/Geodreieck; `bindRulerSignals`+Sync nach ensure/toggle; Ctrl+S flushed harvest; Tests `rulerKeepsSizeWhenSnapToggles` / `note_roundTripKeepsRulerCompassAndSize`
10. ~~**Transform Bild/Sticky**~~ ✅ `imagePoseFromItem`/`stickyPoseFromItem` lesen gebackene Matrix; `normalizeMediaItemPoses` in `applyTransform`+Ctrl+S; Harvest/Duplicate nutzen Pose; Multi-Select: Gruppen-Scale/Rot vor `destroyItemGroup` in Kinder gebacken; Test `transform_matrixHoldsUniformScaleAndRotation`; Livesmoke: Bild-Scale `w=160→335` + Reload behält Größe  
11. ~~**Sticky-Rotation**~~ ✅ `StickyNoteObject.rotation` + JSON `rot`; `stickyPoseFromItem`/`normalizeStickyItemPose` behalten Rot; Create/Harvest/Duplicate; Tests `note_roundTripKeepsTextStickiesAndImages` + `sticky_matrixHoldsNonUniformScaleAndRotation`; Livesmoke: Sticky `rot-smoke` hydrate `rot=35` sichtbar ≈35°; Move+Deselect+Ctrl+S behält `rot:35` (x/y neu); Reload weiter gedreht
12. ~~**Lasso Mehrfach-Nutzung**~~ ✅ `selectionContentItems` expandiert `m_transformGroup` vor Delete/Dup/Copy; `applyTransform` vor Mutation (kein UAF); Page-Parent via `pageAt`→`pageItems_`; `startTransformSession` bake statt barem `destroyItemGroup`; HUD Group/Image; Marquee nicht selektierbar; `lassoCleansUpTwiceAndMarqueeNotSelectable`; Livesmoke: Multi→Ctrl+D (3→6)→Delete→Re-Lasso→Ctrl+S+Reload OK
13. ~~**Stift Hold-UI + Dash/Dot Wahrheit**~~ ✅ Dash/Dot Pipeline war schon da (`createPen`→harvest `ps`→JSON); Hold: `ToolPropertiesPanel`/`ModernToolbar` setzen jetzt auch `holdEnableLine`; PenStudio überschreibt Delay nicht mehr mit 350; Test `penDashedCompletedItemKeepsPenStyle`
14. ~~**blop_tool_tests CMake**~~ ✅ `tests/CMakeLists.txt` baut `blop_tool_tests` (Widgets+Network+ToolManager/Graph/Theme); `ctest`/`blop_tool_tests.exe` führt Lasso/Dash/Hold/Ruler/Eraser/Shape/Dimension inkl. `lassoCleansUpTwiceAndMarqueeNotSelectable`
15. ~~**Lasso An-/Abwählen Livesmoke**~~ ✅ `debugSnapshotTools` 07e: 5 Zyklen select↔deselect (Overlay/Group sauber); Multi→Dup→Delete→Re-Select; `tools.log` alle `→ OK`, 0 FAIL (`BLOP_UI_SNAPSHOT`)
16. ~~**Graph Live-Preview Persistenz**~~ ✅ `GraphObject::stripLivePreviewFunction`; `syncGraphItemsToNote` filtert Preview; `abandonGraphEntrySession` räumt Formelzone+Entry+Model; Test `graph_stripLivePreviewBeforePersist`
17. ~~**Tablet Ghost-Ink**~~ ✅ Legacy `tabletEvent`-Fallback entfernt (zeichnete bei Hand/Bild/Text/Sticky/Ruler echte Strokes); nur noch ToolEngine + Formelzonen-Radierer; Abbruch räumt `drawing_`/`currentPathItem_` ohne Persist
18. ~~**Bild Crop + Opacity Selection**~~ ✅ `startCropSession` nimmt `image_item`; `cropImageItemToScenePath` + Harvest/Undo; Strip-Deckkraft ändert ausgewählte Bilder; Test `image_cropSourceRectIntersection`
19. ~~**Graph OCR Pipeline**~~ ✅ `MathInkRecognitionService` (ONNX→HTTP→Heuristik); Zone+EntryBar Call-Sites; leerer Endpoint fällt auf Heuristik (kein stiller Mobile-Tod); Parse-Fail Status in Zone; Test `mathInk_emptyEndpointFallsBackToHeuristic`
20. ~~**Graph Dual-UI + Preview-Dash**~~ ✅ EntryBar Tippen-only (Ink/OCR entfernt); Legend „Ausdruck tippen“; Zone bleibt Handschrift; `GraphCanvasItem::m_livePreviewIndex` → `Qt::DashLine`; Test `graph_livePreviewIndexIsTransient`
21. ~~**Graph UI Unify**~~ ✅ Create ohne Axis-Modal (`activatePlacedGraph`); + und Legend → dieselbe EntryBar (Tippen + Ink/OCR); Zone nicht mehr Add-Pfad; Selection/Plus NoteChrome; Livesmoke `10c`
22. ~~**Graph Legend + Persist**~~ ✅ Legend: sofortiges Row-Delete, Empty-Text, Preview kein Chip, Abandon-Rebind; Wertetabelle unter Legend; Sync strippt Preview auch via `livePreviewIndex()`
23. ~~**Graph Analyse-Fixes**~~ ✅ Analyse-Menü checkable + `aboutToShow` Sync; Integral-Bounds aus sichtbarem x-Span; Ableitungskurven: Roots/Extrema/Tangente/`evalY` über `asCurveExpr` (f′ statt Source); `selectedRoots()` liefert f′-Nullstellen
24. ~~**Graph Analyse Livesmoke**~~ ✅ `10d`: `x^2-4` Nullstellen ±2, Integral im Fenster, Checkmark, Ableitungskurve `2*x`, f′-Nullstelle, Wertetabelle `f(0)=-4` und Header `f'(x)`; Snapshot startet neben offener Instanz (kein Hand-off)
25. ~~**Snapshot-Abbruch am Text-Commit**~~ ✅ `onSelectionChanged` ignoriert `scene_.clear()` während `setNote` (Undo hat sonst die Legend an einem sterbenden Graph aufgehängt). Fade-Ende löscht den Opacity-Effekt erst nach dem Animations-Stack. Gesamtlauf: `12 text`, `R3` Roundtrip, `tools snapshot done`, 0 FAIL
26. ~~**Graph Erkennung lebendig**~~ ✅ OCR local-first (kein 15s-Hang an totem Localhost); HTTP-Upgrade ≤1.8s; Heuristik abs/frac/x³/trig; EntryBar ↻-Kandidaten; Commit setzt Roots/Extrema für Poly/Trig automatisch
27. ~~**Graph Place → Stift**~~ ✅ Nach Formel-Platzierung: `activatePlacedGraph` wechselt auf Pen + öffnet EntryBar (kein Multi-Spawn bei weiteren Klicks); EntryBar-Fade darf Session nicht mehr wegklicken; Livesmoke `10c`/`10d` grün
28. ~~**Graph Recognition Quality**~~ ✅ Local-Heuristik: Soft-Scoring + Ranking (≤6), nur parsebare Kandidaten; EntryBar Chips klickbar + ↻; Livesmoke `10e` ink-inject; Test `mathInk_rankedCandidatesAreParseable`
29. ~~**Parser e + xe^2**~~ ✅ Freies `e` (Euler), implizite Multiplikation `xe`/`2e`/`ex`; `exp()` unverändert; Slow-Smoke tippt `xe^2`; Test `mathExpr_eulerConstantAndXe2`
30. ~~**Graph fest + Ink-Stift + i/j/Vars**~~ ✅ EntryBar Ink-Pad: Tablet/Touch (+ View-Forward); Graph nicht mehr drag-movable; Tap außerhalb → schreiben; Tap Graph → EntryBar; Parser `i`/`j` (Realteil) + freie Variablen
31. ~~**OCR Cloud-first + Graph-Tap ruhig**~~ ✅ Erkennung wartet auf StudyFlow/Gemini (8s), Heuristik nur Fallback; EntryBar „Cloud-Erkennung…“; Graph-Taps ohne `graphChanged`-Jitter; kein Base-Drag
32. ~~**OCR → blop-study.com**~~ ✅ Default-Endpoint `https://www.blop-study.com/api/ai/math-ink/recognize` (Render/Produktion); lokal weiter per `BLOP_MATH_OCR_URL`



## Gemini-Argon Master-Prompt

Ein Tool pro Lauf. Modell: `gemini-4-argon-medium` (bei Limit: `inherit` / Auto).

```
Du arbeitest im Blop-Repo (Qt 6 / C++17). Ziel: EIN Werkzeug verbessern.

Tool: <NAME> / ToolMode::<Mode> / Klasse <Class> in <path>

Kontext (unverändert lassen, außer nötig):
- Persistenz A4: MultiPageNoteView harvest/hydrate + NoteManager JSON
- Infinite: CanvasView
- Chrome: ToolOptionsStrip, ModernToolbar
- AGENTS.md Build: ./scripts/blop-local.ps1 build

Auftrag:
1) Lies Klasse + alle Call-Sites (Registrierung, Strip, Toolbar, Persistenz).
2) Liste konkrete Bugs/Lücken mit Datei:Zeile.
3) Schlage maximal 3 priorisierte Fixes vor (P0 Persistenz/Crash, P1 UX, P2 Polish).
4) Wenn environment=agent: implementiere nur P0 (+ P1 wenn klein), baue mit blop-local.ps1 build, keine Commits ohne Auftrag.
5) Antworte auf Deutsch: Status vorher/nachher, Diff-Kurzfassung, offene Risiken.

Nicht anfassen: Molecule/Formula UI-Lügen in einem anderen Lauf; keine Massen-Refactors.
```

### Eraser-Lauf (ausgefüllt)

```
Tool: Radierer / ToolMode::Eraser / Klasse EraserTool in tools/EraserTool.h
P0: Nach Pixel-/Objekt-Radieren Note-Modell syncen (contentModified → scheduleStrokeSync;
    filled-Pfade in harvest/hydrate behalten). Reload muss Löcher behalten.
```

## Workflow

1. Queue-Eintrag wählen.  
2. Agent mit Master-Prompt + einem Tool starten.  
3. Verify: `./scripts/blop-local.ps1 br` → zeichnen, speichern, Notiz neu öffnen, Strip prüfen.  
4. Gate: nächstes Tool erst wenn Reload den Inhalt behält (außer Laser).  
5. Diese Datei: Status/Persistenz-Zeile aktualisieren.  
