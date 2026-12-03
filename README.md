# Birthdays

The coming birthdays of the people you choose, with the age they turn ("Ralf turns 40", "In 5 days"), and the days
someone you loved died, with the years since ("Grandma, 2 years since passing", "Today").

The tile lists the next days, soonest first: a name, what the day is, and when ("Today", "Tomorrow", "In 3 days", and
the date further ahead). Birthdays have an amber dot, days of a person who died a purple one; a birthday today is in
the screen's accent colour. On a small tile it shows the next day alone, as large as the tile allows.

On the day itself a popup says who it is: "Today: Ralf, turns 40". It shows once that day, from 8 in the morning while
the screen is awake, and goes with a tap or its X.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Birthdays** tile from the library's Plugins group. A larger tile shows more days at once: up to
   16 rows, and the tile can be as large as the screen's whole grid (5×5 on the 10-inch screens).
3. In the inspector, choose your birthday calendar of Home Assistant as the tile's entity (a Local Calendar, Google,
   CalDAV, or one an integration makes).
4. Optional: add people under **People** that are not in the calendar, one line each: the name, the birthday and, for
   someone who died, the day they died. For example `Ralf, 05.12.1986` or `Grandma, 02.03.1938, 30.11.2024`.
5. Optional: choose a calendar of appointments under **Appointments in the popup**; the popup then shows the day's
   appointments too, with their times.
6. Optional: switch off **Birthdays of the departed** or **Days of remembrance** if you do not want those shown (they
   apply to the people typed in).
7. Optional: under **Layout**, choose **Whole sentence** for one line per entry, as in Home Assistant ("Toni feiert den
   40. Geburtstag", "Augenarzt, 08:00 - 09:00"), instead of **Two lines** (the name, "turns 40" under it). About twice
   as many fit the tile.
8. Optional: switch on **Always the date** to show the date for the coming 7 days too, instead of "In 3 days".

## The calendar's titles

The tile asks Home Assistant for the calendar's events of the coming year and reads their titles:

| Title | On the tile |
|---|---|
| `Toni feiert den 40. Geburtstag` | Toni · turns 40 |
| `Mutti ist heute vor 24 Jahren gestorben` | Mutti · 24 years since passing |
| `Oma wäre heute 90 geworden` | Oma · would be 90 |
| `Ralf turns 40` | Ralf · turns 40 |
| `Geburtstag Ralf`, `Todestag Oma` | Ralf · Birthday, Oma · Day of remembrance |
| anything else, such as `Augenarzt` | the title whole, with a blue dot, and its time when it has one (08:00 - 09:00) |

Emoji in the titles are left out: the screen's fonts do not have them. The age comes from the title, so a calendar
whose titles say it (as the Anniversaries and Birthdays integrations make them) shows it; one with only names shows
"Birthday". The answer of Home Assistant holds about 25 events; the tile shows the first of them.

## The popup

Two settings, in the plugin's details on the screen's Plugins tab, on the screen's own settings page (Settings,
Plugins, Birthdays) and in Home Assistant as entities of the screen:

- **Popup on the day** (on by default): whether the popup shows at all.
- **Popup from**: the hour from which it shows (8 is 8 in the morning). A screen that is asleep then shows it when it
  wakes, so it never lights the room at night.

The popup knows the calendar and people of a Birthdays tile once that tile's page has been on the glass since the
screen started; on most screens that is right away. It asks the calendar for today's events when it shows. With several Birthdays tiles it shows everyone of them, each once.

## Writing the dates

- Day.month.year (`05.12.1986`), year-month-day (`1986-12-05`) or day/month/year (`05/12/1986`).
- Leave out the year when you do not know it (`05.12.`): the tile then says "Birthday" without an age.
- The first date is the birthday, the second the day of death. A `+` before it (`+ 30.11.2024`) is fine too.
- Someone born on the 29th of February has their birthday on the 28th in other years.

## Good to know

- Tried on the CrowPanel Advanced 10.1 ESP32-P4.
- Up to 16 people typed in per tile, and as many as the calendar has; up to 16 rows on the tile.
- The tile counts on the screen's own clock and moves on at midnight.
- It uses no internet service. The calendar's events come from Home Assistant through Tessera
  (`calendar.get_events`); the people typed in stay in the tile's settings.

## A hobby project

I make this plugin in my spare time, privately and not for money, and share it free as open source under the
[MIT License](LICENSE). It stays free: there is no paid version, no paid feature and no paid support.

Bug reports and ideas are welcome. Please keep in mind:

- There is no support and no promised response time. I answer when I can, and that may take days or weeks.
- Not every wish gets built. I add what fits the plugin and what I can keep working for a long time.
- Pull requests are welcome. For a larger change, please open an issue first, so we can agree on the way.

### No warranty, no liability

The plugin comes "as is", without any warranty and without promised support, updates or fixes. You use it at your own
risk. As far as the law allows, I am not liable for any damage or loss of data from using it. The full terms are in
the [MIT License](LICENSE).

### Buy me a coffee

If the plugin is useful to you and you would like to say thank you, you can buy me a coffee. It is entirely voluntary:
a thank-you, not a payment. It buys no support, no feature and no response time, and the plugin is the same for
everyone, whether they give or not.

[![Buy me a coffee](https://img.buymeacoffee.com/button-api/?text=Buy%20me%20a%20coffee&emoji=%E2%98%95&slug=kuehnhackel&button_colour=FFDD00&font_colour=000000&font_family=Cookie&outline_colour=000000&coffee_colour=ffffff)](https://buymeacoffee.com/kuehnhackel)

☕ [buymeacoffee.com/kuehnhackel](https://buymeacoffee.com/kuehnhackel)
