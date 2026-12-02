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
   Tage auf einmal.
3. Wähle im Inspektor deinen Geburtstagskalender aus Home Assistant als Entität der Kachel (Local Calendar, Google,
   CalDAV oder einen, den eine Integration anlegt).
4. Optional: Trag unter **Personen** Leute ein, die nicht im Kalender stehen, eine Zeile pro Person: Name, Geburtstag
   und bei Verstorbenen der Todestag. Zum Beispiel `Ralf, 05.12.1986` oder `Oma, 02.03.1938, 30.11.2024`.
5. Optional: Wähle unter **Termine im Popup** einen Terminkalender (zum Beispiel `calendar.termine`); das Popup zeigt
   dann auch die Termine des Tages mit Uhrzeit.
6. Optional: Schalte **Geburtstage Verstorbener** oder **Todestage** aus, wenn du sie nicht sehen möchtest (das gilt für
   die eingetragenen Personen).

## Die Titel im Kalender

Die Kachel fragt Home Assistant nach den Terminen des nächsten Jahres und liest ihre Titel:

| Titel | Auf der Kachel |
|---|---|
| `Toni feiert den 40. Geburtstag` | Toni · wird 40 |
| `Mutti ist heute vor 24 Jahren gestorben` | Mutti · 24 Jahre verstorben |
| `Oma wäre heute 90 geworden` | Oma · wäre 90 geworden |
| `Geburtstag Ralf`, `Todestag Oma` | Ralf · Geburtstag, Oma · Todestag |
| alles andere | der ganze Titel, mit blauem Punkt |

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
- Bis zu 16 eingetragene Personen pro Kachel, und so viele, wie der Kalender hat.
- Die Kachel zählt mit der Uhr des Bildschirms und springt um Mitternacht weiter.
- Sie nutzt keinen Internetdienst. Die Termine kommen über Tessera aus Home Assistant (`calendar.get_events`); die
  eingetragenen Personen bleiben in den Einstellungen der Kachel.
