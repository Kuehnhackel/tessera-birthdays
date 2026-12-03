# Geburtstage

Die nächsten Geburtstage der Menschen, die du einträgst, mit dem Alter, das sie erreichen („Ralf wird 40“, „In 5
Tagen“), und die Todestage lieber Menschen mit den Jahren seitdem („Oma, 2 Jahre verstorben“, „Heute“).

Die Kachel listet die nächsten Tage, der nächste zuerst: Name, was ansteht und wann („Heute“, „Morgen“, „In 3 Tagen“,
weiter entfernt das Datum). Geburtstage haben einen bernsteinfarbenen Punkt, Tage Verstorbener einen violetten; ein
Geburtstag heute steht in der Akzentfarbe des Bildschirms. Auf einer kleinen Kachel steht nur der nächste Tag, so groß
wie es passt.

Am Tag selbst zeigt ein Popup, wer es ist: „Heute: Ralf, wird 40“. Es erscheint einmal an dem Tag, ab 8 Uhr, wenn der
Bildschirm wach ist, und verschwindet mit einem Tipp oder dem X.

## Einrichten

1. Füge das Plugin in Tessera einem Bildschirm hinzu. Der Bildschirm wird einmal neu gebaut.
2. Lege unter Layout die Kachel **Geburtstage** aus der Gruppe Plugins der Bibliothek an. Eine größere Kachel zeigt mehr
   Tage auf einmal: bis zu 16 Zeilen, und sie kann so groß sein wie das ganze Raster des Bildschirms (auf den
   10-Zoll-Bildschirmen 5×5).
3. Wähle im Inspektor deinen Geburtstagskalender aus Home Assistant als Entität der Kachel (Local Calendar, Google,
   CalDAV oder einen, den eine Integration anlegt).
4. Optional: Trag unter **Personen** Leute ein, die nicht im Kalender stehen, eine Zeile pro Person: Name, Geburtstag
   und bei Verstorbenen der Todestag. Zum Beispiel `Ralf, 05.12.1986` oder `Oma, 02.03.1938, 30.11.2024`.
5. Optional: Wähle unter **Termine im Popup** einen Terminkalender (zum Beispiel `calendar.termine`); das Popup zeigt
   dann auch die Termine des Tages mit Uhrzeit.
6. Optional: Schalte **Geburtstage Verstorbener** oder **Todestage** aus, wenn du sie nicht sehen möchtest (das gilt für
   die eingetragenen Personen).
7. Optional: Wähle unter **Darstellung** **Ganzer Satz** für eine Zeile pro Eintrag wie in Home Assistant („Toni feiert
   den 40. Geburtstag“, „Augenarzt, 08:00 - 09:00“) statt **Zwei Zeilen** (Name und „wird 40“ darunter). Dann passen
   etwa doppelt so viele Einträge in die Kachel.
8. Optional: Schalte **Immer das Datum** ein, damit auch die nächsten 7 Tage mit Datum statt „In 3 Tagen“ stehen.

## Die Titel im Kalender

Die Kachel fragt Home Assistant nach den Terminen des nächsten Jahres und liest ihre Titel:

| Titel | Auf der Kachel |
|---|---|
| `Toni feiert den 40. Geburtstag` | Toni · wird 40 |
| `Mutti ist heute vor 24 Jahren gestorben` | Mutti · 24 Jahre verstorben |
| `Oma wäre heute 90 geworden` | Oma · wäre 90 geworden |
| `Geburtstag Ralf`, `Todestag Oma` | Ralf · Geburtstag, Oma · Todestag |
| alles andere, etwa `Augenarzt` | der ganze Titel, mit blauem Punkt, und die Uhrzeit, wenn er eine hat (08:00 - 09:00) |

Emojis im Titel lässt die Kachel weg, die Schriften des Bildschirms haben sie nicht. Das Alter kommt aus dem Titel:
Ein Kalender, dessen Titel es nennen (wie bei den Integrationen Anniversaries oder Birthdays), zeigt es; einer mit nur
Namen zeigt „Geburtstag“. Die Antwort von Home Assistant fasst etwa 25 Termine; die Kachel zeigt die ersten davon.

## Das Popup

Zwei Einstellungen, in den Plugin-Details im Plugins-Tab des Bildschirms, in den Einstellungen am Bildschirm selbst
(Einstellungen, Plugins, Geburtstage) und in Home Assistant als Entitäten des Bildschirms:

- **Popup am Tag selbst** (standardmäßig an): ob das Popup überhaupt erscheint.
- **Popup ab**: ab welcher Stunde es erscheint (8 ist 8 Uhr morgens). Schläft der Bildschirm dann, erscheint es beim
  Aufwachen, so leuchtet nachts nichts auf.

Das Popup kennt Kalender und Personen einer Geburtstage-Kachel, sobald deren Seite seit dem Start des Bildschirms
einmal zu sehen war, und fragt beim Erscheinen den Kalender nach den Terminen von heute; auf den meisten Bildschirmen ist das sofort so. Bei mehreren Kacheln zeigt es alle, jede Person einmal.

## Daten schreiben

- Tag.Monat.Jahr (`05.12.1986`), Jahr-Monat-Tag (`1986-12-05`) oder Tag/Monat/Jahr (`05/12/1986`).
- Ohne Jahr (`05.12.`), wenn du es nicht weißt: Die Kachel schreibt dann „Geburtstag“ ohne Alter.
- Das erste Datum ist der Geburtstag, das zweite der Todestag. Ein `+` davor (`+ 30.11.2024`) geht auch.
- Wer am 29. Februar geboren ist, hat in anderen Jahren am 28. Geburtstag.

## Gut zu wissen

- Getestet auf dem CrowPanel Advanced 10.1 ESP32-P4.
- Bis zu 16 eingetragene Personen pro Kachel, und so viele, wie der Kalender hat; bis zu 16 Zeilen auf der Kachel.
- Die Kachel zählt mit der Uhr des Bildschirms und springt um Mitternacht weiter.
- Sie nutzt keinen Internetdienst. Die Termine kommen über Tessera aus Home Assistant (`calendar.get_events`); die
  eingetragenen Personen bleiben in den Einstellungen der Kachel.

## Ein Hobbyprojekt

Ich mache dieses Plugin in meiner Freizeit, privat und nicht für Geld, und teile es kostenlos als Open Source unter der
[MIT-Lizenz](LICENSE). Es bleibt kostenlos: Es gibt keine bezahlte Version, keine bezahlten Funktionen und keinen
bezahlten Support.

Fehlermeldungen und Ideen sind willkommen. Bitte bedenke dabei:

- Es gibt keinen Support und keine zugesagte Antwortzeit. Ich antworte, wenn ich Zeit habe, und das kann Tage oder
  Wochen dauern.
- Nicht jeder Wunsch wird umgesetzt. Ich baue ein, was zum Plugin passt und was ich auf Dauer pflegen kann.
- Pull Requests sind willkommen. Für eine größere Änderung öffne bitte zuerst ein Issue, damit wir uns über den Weg
  einig werden.

### Keine Gewährleistung, keine Haftung

Das Plugin wird so bereitgestellt, wie es ist, ohne Gewährleistung und ohne zugesagten Support, Updates oder
Fehlerbehebungen. Du nutzt es auf eigenes Risiko. Soweit gesetzlich zulässig, hafte ich nicht für Schäden oder
Datenverlust durch seine Nutzung. Die vollständigen Bedingungen stehen in der [MIT-Lizenz](LICENSE).

### Spendier mir einen Kaffee

Wenn dir das Plugin nützt und du Danke sagen möchtest, kannst du mir einen Kaffee spendieren. Das ist ganz freiwillig:
ein Dankeschön, keine Bezahlung. Es kauft keinen Support, keine Funktion und keine Antwortzeit, und das Plugin ist für
alle gleich, ob sie etwas geben oder nicht.

[![Buy me a coffee](https://img.buymeacoffee.com/button-api/?text=Buy%20me%20a%20coffee&emoji=%E2%98%95&slug=kuehnhackel&button_colour=FFDD00&font_colour=000000&font_family=Cookie&outline_colour=000000&coffee_colour=ffffff)](https://buymeacoffee.com/kuehnhackel)

☕ [buymeacoffee.com/kuehnhackel](https://buymeacoffee.com/kuehnhackel)
