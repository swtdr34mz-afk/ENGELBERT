# HANDOFF – ENGELBERT (Harfe)

**Stand 27.12.2026:** Klang-Engine steht, Hörbeispiel 1 ist verschickt, Rückmeldung fehlt. Noch kein Plugin, keine Oberfläche, keine Build-Abläufe auf `main`.

**Entschieden:** Name ENGELBERT. Erst Klang, dann Plugin und GUI. Große Konzertharfe zuerst, danach evtl. kleine keltische (Folk Harp aus VCSL, `measure.py folk`). Drei Referenzaufnahmen des Auftraggebers sind der Maßstab (nicht im Repo).
**Idee Optik:** mürrischer geschnitzter Barockengel ganz nah, abblätterndes Blattgold, Staub in den Ritzen. Nichts, was an die Arbeitskleidungsfirma erinnert (kein Strauß).

**Technik**
- `tools/measure.py harp x.npz` zerlegt 23 gemessene Saiten in je 168 lange und 220 kurze Schwingungen, `tools/header.py x.npz src/Concert.h concert` macht Zahlen daraus. Quelle VCSL (CC0).
- `src/Harp.h` die Saiten, `src/Player.h` Bühne, Hall, Schutz. `core/` aus FLÜGELSCHLAG.
- `tools/render.cpp` spielt Ereignisse, `tools/demos.py` das Hörbeispiel. Prüfen: `check.py` (gegen die Aufnahme), `even.py RENDER [src/Trim.h]` (Lautstärke, Farbe, Startknackser je Saite; mit Trim.h gleicht es die Lautstärke an).

**Gelernt**
- Jede lange Schwingung startet mit einer Begleiterin bei null, die kurzen öffnen über 1,4 ms. Sonst knackt der Anfang, sobald eine Saite verschoben oder leiser gespielt wird.
- Die kurzen Schwingungen nicht perfekt anpassen (Dämpfung 1.5e-2): sonst heben sich riesige Werte auf.
- Nachbarsaiten gleichen ihre Farbe an (`PARTIAL`), sonst springt der Klang zwischen zwei Messungen.

**Nächster Schritt:** Rückmeldung einarbeiten, dann Repo-Abläufe auf `main`, Plugin mit SCALE (Pedale), RING, FINGER, HALO, danach GUI.
