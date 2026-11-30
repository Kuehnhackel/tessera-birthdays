# Birthdays

The coming birthdays of the people you choose, with the age they turn ("Ralf turns 40", "In 5 days"), and the days
someone you loved died, with the years since ("Grandma, 2 years since passing", "Today").

The tile lists the next days, soonest first: a name, what the day is, and when ("Today", "Tomorrow", "In 3 days", and
the date further ahead). Birthdays have an amber dot, days of a person who died a purple one; a birthday today is in
the screen's accent colour. On a small tile it shows the next day alone, as large as the tile allows.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Birthdays** tile from the library's Plugins group. A larger tile shows more days at once.
3. In the inspector, add a line under **People** for each person: the name, the birthday and, for someone who died, the
   day they died. For example `Ralf, 05.12.1986` or `Grandma, 02.03.1938, 30.11.2024`.
4. Optional: switch off **Birthdays of the departed** or **Days of remembrance** if you do not want those shown.

## Writing the dates

- Day.month.year (`05.12.1986`), year-month-day (`1986-12-05`) or day/month/year (`05/12/1986`).
- Leave out the year when you do not know it (`05.12.`): the tile then says "Birthday" without an age.
- The first date is the birthday, the second the day of death. A `+` before it (`+ 30.11.2024`) is fine too.
- Someone born on the 29th of February has their birthday on the 28th in other years.

## Good to know

- Up to 16 people per tile; put a second tile on the page for more.
- The tile counts on the screen's own clock and moves on at midnight.
- It uses nothing outside the screen: no Home Assistant entity and no internet service. The names and dates stay in the
  tile's settings.
