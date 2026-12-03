# Changelog

## 0.5.1
- New switch **Always the date**: the date in every row, also for the coming week instead of "In 3 days".

## 0.5.0
- A taller tile shows up to 16 rows instead of 6, and the tile can be as large as the screen's whole grid (up to 9×9).
- New option **Layout**: **Whole sentence** shows each entry on one line, as Home Assistant writes it ("Toni feiert den
  40. Geburtstag", "Mutti ist vor 24 Jahren gestorben"), so about twice as many fit.
- Appointments of the tile's calendar ("Augenarzt") show their time ("08:00 - 09:00").

## 0.4.2
- The README says what the plugin is: a hobby project, free, without warranty, with a way to say thanks.

## 0.4.1
- The README says which screen the plugin was tried on.

## 0.4.0
- The popup on the day can show the day's appointments too, with their times ("Augenarzt, 08:00 - 09:00"): choose
  their calendar under **Appointments in the popup** in the tile's inspector. It shows even on a day with only
  appointments.

## 0.3.0
- The tile reads a calendar of Home Assistant: choose it as the tile's entity. Titles such as "Toni feiert den 40.
  Geburtstag", "Mutti ist heute vor 24 Jahren gestorben" or "Oma wäre heute 90 geworden" show as the name and what the
  day is; other titles show whole. No more limit of 16 people.
- The popup on the day reads the calendar too.
- The editor shows the calendar's next event on the tile.
- The people typed in stay, beside the calendar or instead of it.

## 0.2.1
- The tile shows its name from the editor ("Name on the screen") as a heading over the list, when it has one and
  the tile has room for it.
- The editor's placeholder says what the tile shows instead of an example that looked like real data.

## 0.2.0
- A popup on the day itself: who has a birthday or a day of remembrance today, once that day, from 8 in the morning
  while the screen is awake. Tap it or its X to close it.
- Two new settings in the plugin's details and on the screen's settings page: **Popup on the day** (on by default) and
  **Popup from** (the hour).

## 0.1.0
- First version: a tile with the coming birthdays and the age people turn, and the days of remembrance of people who
  died, with the years since.
