# Geburtstage

Die nächsten Geburtstage der Menschen, die du einträgst, mit dem Alter, das sie erreichen („Ralf wird 40“, „In 5
Tagen“), und die Todestage lieber Menschen mit den Jahren seitdem („Oma, 2 Jahre verstorben“, „Heute“).

Die Kachel listet die nächsten Tage, der nächste zuerst: Name, was ansteht und wann („Heute“, „Morgen“, „In 3 Tagen“,
weiter entfernt das Datum). Geburtstage haben einen bernsteinfarbenen Punkt, Tage Verstorbener einen violetten; ein
Geburtstag heute steht in der Akzentfarbe des Bildschirms. Auf einer kleinen Kachel steht nur der nächste Tag, so groß
wie es passt.

## Einrichten

1. Füge das Plugin in Tessera einem Bildschirm hinzu. Der Bildschirm wird einmal neu gebaut.
2. Lege unter Layout die Kachel **Geburtstage** aus der Gruppe Plugins der Bibliothek an. Eine größere Kachel zeigt mehr
   Tage auf einmal.
3. Trage im Inspektor unter **Personen** für jede Person eine Zeile ein: Name, Geburtstag und bei Verstorbenen den
   Todestag. Zum Beispiel `Ralf, 05.12.1986` oder `Oma, 02.03.1938, 30.11.2024`.
4. Optional: Schalte **Geburtstage Verstorbener** oder **Todestage** aus, wenn du sie nicht sehen möchtest.

## Daten schreiben

- Tag.Monat.Jahr (`05.12.1986`), Jahr-Monat-Tag (`1986-12-05`) oder Tag/Monat/Jahr (`05/12/1986`).
- Ohne Jahr (`05.12.`), wenn du es nicht weißt: Die Kachel schreibt dann „Geburtstag“ ohne Alter.
- Das erste Datum ist der Geburtstag, das zweite der Todestag. Ein `+` davor (`+ 30.11.2024`) geht auch.
- Wer am 29. Februar geboren ist, hat in anderen Jahren am 28. Geburtstag.

## Gut zu wissen

- Bis zu 16 Personen pro Kachel; für mehr eine zweite Kachel auf die Seite legen.
- Die Kachel zählt mit der Uhr des Bildschirms und springt um Mitternacht weiter.
- Sie braucht nichts außerhalb des Bildschirms: keine Home-Assistant-Entität und keinen Internetdienst.
