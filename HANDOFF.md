# HANDOFF – ENGELBERT (Harfe)

**Stand 27.12.2026:** Klang-Engine steht. Hörbeispiel 1: „noch etwas zu sehr nach Synthesizer, aber richtige Richtung“. Hörbeispiel 2 verschickt, danach ging es ohne weitere Klangkritik an die GUI (zweiter echter Zupfer je Saite, Holz/Finger/Luft zwischen den Teiltönen, Hall ohne Tonhöhenschwankung). Noch kein Plugin, keine Oberfläche, keine Build-Abläufe auf `main`.

**Entschieden:** Name ENGELBERT. Erst Klang, dann Plugin und GUI. Große Konzertharfe zuerst, danach evtl. kleine keltische (Folk Harp aus VCSL, `measure.py folk`). Drei Referenzaufnahmen des Auftraggebers sind der Maßstab (nicht im Repo).
**GUI (Entwurf 1 verschickt, Rückmeldung fehlt):** Das Bild des Auftraggebers (Marmorengel mit goldener Harfe) ist das Panel selbst, nicht nachgebaut. Saiten kerzengerade, Regler links, Harfe rechts, Tafel mit SCALE/HARP/OCTAVE/SAG/TAPE ganz rechts, dunkler Marmor und Gold, 1500 x 960. Leuchtfarbe warmes Heiligenschein-Licht. Abgelehnt: Engel in 3D nachbauen.
- `tools/design/panel.py` (Blender, `pip install bpy`) rendert Leiste, Reglertafel, Worttafel und Regler durchsichtig. `clean_room.py` und `clean.py` nehmen die krummen Saiten aus dem Bild (Pfade oben in den Dateien anpassen), Ergebnis `tools/design/art/angel-clean.png` und `hand.png` (nahe Hand liegt vor den Saiten). `draft.py PANEL.exr OUT.png` setzt alles zusammen, zeichnet Saiten, Schrift, Licht.
- Bild und Ergebnis sind noch NICHT im Repo (öffentlich): erst nach dem Okay. Ein neuer Chat braucht das Bild noch einmal.
- Schrift Fraunces (OFL, `fonts/`).

**Technik**
- `tools/measure.py harp x.npz` zerlegt 23 Saiten (fest gezupft, 16 davon auch sanft) in je bis zu 168 lange und 220 kurze Schwingungen plus Geräusch in 12 Bändern, `tools/header.py x.npz src/Concert.h concert` macht Zahlen daraus. Quelle VCSL (CC0).
- `src/Harp.h` die Saiten, `src/Player.h` Bühne, Hall, Schutz. `core/` aus FLÜGELSCHLAG.
- `tools/render.cpp` spielt Ereignisse, `tools/demos.py` das Hörbeispiel. Prüfen: `check.py` (gegen die Aufnahme), `even.py RENDER [src/Trim.h]` (Lautstärke, Farbe, Startknackser je Saite; mit Trim.h gleicht es die Lautstärke an).

**Gelernt**
- Jede lange Schwingung startet mit einer Begleiterin bei null, die kurzen öffnen über 1,4 ms. Sonst knackt der Anfang, sobald eine Saite verschoben oder leiser gespielt wird.
- Die kurzen Schwingungen nicht perfekt anpassen (Dämpfung 1.5e-2): sonst heben sich riesige Werte auf.
- Nachbarsaiten gleichen ihre Farbe an (`PARTIAL`), sonst springt der Klang zwischen zwei Messungen.

- Synthetisch klang: nichts zwischen den Teiltönen (bis 40 dB zu leise), jeder Zupfer dasselbe Innenleben. `tools/alive.py RENDER` misst genau das gegen die echten Zupfer.
- Die leisen letzten Momente der Aufnahmen sind Bandrauschen, nicht Holz: Geräusch muss fallen, in den Höhen schneller.
- Lautstärke neu angleichen: `even.py RENDER src/Trim.h 0` (feste Zupfer) und `1` (sanfte), dazwischen und danach neu bauen.

**Nächster Schritt:** Rückmeldung einarbeiten, dann Repo-Abläufe auf `main`, Plugin mit SCALE (Pedale), RING, FINGER, HALO, danach GUI.
