#include "birthdays.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include "esphome/core/helpers.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::birthdays {

using tessera::Font;
namespace ui = tessera::ui;

// ---- Days and dates ----

// Days since 1970-01-01 of a date (Howard Hinnant's days_from_civil): two of these subtract to whole days.
static int32_t civil_days(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return era * 146097 + static_cast<int32_t>(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}

static bool leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

// A day of the year in a given year: the 29th of February is the 28th in a year without it.
static int32_t day_in(int year, int month, int day) {
  if (month == 2 && day == 29 && !leap(year)) day = 28;
  return civil_days(year, static_cast<unsigned>(month), static_cast<unsigned>(day));
}

// A date as people type it: "05.12.1986", "5.12.", "1986-12-05". The year is 0 when it is left out.
static Date parse_date(const char *s) {
  Date d;
  int a = 0, b = 0, c = 0, n = 0;
  if (sscanf(s, "%4d-%2d-%2d%n", &a, &b, &c, &n) == 3 && s[n] == '\0') {
    d.year = a, d.month = b, d.day = c;
  } else if (sscanf(s, "%2d.%2d.%4d%n", &a, &b, &c, &n) == 3 && s[n] == '\0') {
    d.day = a, d.month = b, d.year = c < 100 ? 0 : c;
  } else if (sscanf(s, "%2d.%2d%n", &a, &b, &n) == 2 && (s[n] == '\0' || (s[n] == '.' && s[n + 1] == '\0'))) {
    d.day = a, d.month = b;
  } else if (sscanf(s, "%2d/%2d/%4d%n", &a, &b, &c, &n) == 3 && s[n] == '\0') {
    d.day = a, d.month = b, d.year = c < 100 ? 0 : c;  // 05/12/1986: day first, as in most of Europe
  }
  if (!d.valid()) return Date{};
  return d;
}

// ---- The people, and what comes next of them ----

// "Ralf, 05.12.1986" or "Oma 02.03.1938 + 30.11.2024": every word that is a date is a date (the first the birthday,
// the second the day of death), a lone "+" is skipped, and the rest is the name.
static bool parse_person(const char *line, Person &p) {
  char buf[72];
  strncpy(buf, line, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';
  std::string name;
  int dates = 0;
  for (char *word = strtok(buf, " ,;|\t"); word; word = strtok(nullptr, " ,;|\t")) {
    const char *w = word;
    if (*w == '+' || *w == '*') ++w;  // "+30.11.2024", "*05.12.1986"
    if (!*w) continue;
    const Date d = parse_date(w);
    if (d.valid()) {
      if (dates == 0) p.born = d;
      else if (dates == 1) p.died = d, p.departed = true;
      ++dates;
      continue;
    }
    if (!name.empty()) name += ' ';
    name += word;
  }
  if (name.empty() || dates == 0) return false;
  strncpy(p.name, name.c_str(), sizeof(p.name) - 1);
  p.name[sizeof(p.name) - 1] = '\0';
  return true;
}

static constexpr int MAX_ROWS = 16;  // a tall tile shows as many as fit, up to this
static constexpr int POPUP_ROWS = 6;
static constexpr int CALENDAR_DAYS = 366;

static void copy_name(char (&to)[40], const char *from) {
  strncpy(to, from, sizeof(to) - 1);
  to[sizeof(to) - 1] = '\0';
}

// ---- Days of the people typed in ----

// The next day of a date from today on, as an event; false when there is none (someone not born yet).
static bool next_of(const Date &d, int32_t today, int year, Kind kind, const char *name, Event &e) {
  int32_t day = day_in(year, d.month, d.day);
  int y = year;
  if (day < today) day = day_in(++y, d.month, d.day);
  // A remembrance starts the year after the death: the day itself is no anniversary yet.
  if (kind == Kind::REMEMBRANCE && d.year && y <= d.year) {
    y = d.year + 1;
    day = day_in(y, d.month, d.day);
  }
  if (kind != Kind::REMEMBRANCE && d.year && y < d.year) return false;
  e.day = day;
  e.years = d.year ? y - d.year : -1;
  e.kind = kind;
  e.time[0] = '\0';  // a person's day is a whole day
  copy_name(e.name, name);
  return true;
}

// Every coming day of the people of a slot, added to `events`; the new count.
static int gather(const Slot &s, int32_t today, int year, Event *events, int count) {
  for (int i = 0; i < s.count && count < MAX_EVENTS; ++i) {
    const Person &p = s.people[i];
    if ((!p.departed || s.departed_birthdays) &&
        next_of(p.born, today, year, p.departed ? Kind::DEPARTED_BIRTHDAY : Kind::BIRTHDAY, p.name, events[count]))
      ++count;
    if (p.departed && s.remembrance && count < MAX_EVENTS &&
        next_of(p.died, today, year, Kind::REMEMBRANCE, p.name, events[count]))
      ++count;
  }
  return count;
}

static void sort_events(Event *events, int count) {
  std::sort(events, events + count, [](const Event &a, const Event &b) {
    if (a.day != b.day) return a.day < b.day;
    const bool aa = a.kind == Kind::APPOINTMENT, ba = b.kind == Kind::APPOINTMENT;
    if (aa != ba) return ba;                                   // people first, then the appointments
    if (strcmp(a.time, b.time) != 0) return strcmp(a.time, b.time) < 0;  // a whole day ("") first
    return strcmp(a.name, b.name) < 0;
  });
}

// ---- Events of a calendar ----

// The title without what the screen's fonts lack: emoji (four bytes in UTF-8), the signs around U+2600 (a heart),
// joiners and variation selectors. Letters with accents stay.
static std::string printable(const char *s) {
  std::string out;
  for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); *p;) {
    const unsigned char c = *p;
    int len = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 1;
    bool keep = len < 4;
    if (len == 3 && (c == 0xE2 || (c == 0xEF && p[1] == 0xB8))) keep = false;  // U+2000-2FFF, U+FE00-FE0F
    for (int i = 1; i < len; ++i)
      if (!p[i]) { len = i; keep = false; break; }   // a character cut off at the end
    if (keep) out.append(reinterpret_cast<const char *>(p), len);
    p += len;
  }
  while (!out.empty() && (out.back() == ' ' || out.back() == '-' || out.back() == ',')) out.pop_back();
  while (!out.empty() && out.front() == ' ') out.erase(0, 1);
  return out;
}

static bool contains(const std::string &s, const char *word) { return s.find(word) != std::string::npos; }

// The first number at or after `from`, -1 for none.
static int number_after(const std::string &s, size_t from) {
  for (size_t i = from; i < s.size(); ++i)
    if (isdigit(static_cast<unsigned char>(s[i]))) return atoi(s.c_str() + i);
  return -1;
}

// What a calendar's title says: "Toni feiert den 40. Geburtstag", "Mutti ist heute vor 24 Jahren gestorben",
// "Oma wäre heute 90 geworden", "Ralf turns 40". The name is what comes before the words; a title the tile does not
// know is shown whole.
static void read_title(const char *summary, Event &e) {
  const std::string t = printable(summary);
  struct Pattern { const char *words; Kind kind; };
  static const Pattern patterns[] = {
      {" feiert den ", Kind::BIRTHDAY},     {" feiert ", Kind::BIRTHDAY},
      {" wird ", Kind::BIRTHDAY},           {" turns ", Kind::BIRTHDAY},
      {" wäre ", Kind::DEPARTED_BIRTHDAY},  {" würde ", Kind::DEPARTED_BIRTHDAY},
      {" ist heute vor ", Kind::REMEMBRANCE}, {" ist vor ", Kind::REMEMBRANCE},
      {" verstarb ", Kind::REMEMBRANCE},    {" died ", Kind::REMEMBRANCE},
  };
  for (const Pattern &p : patterns) {
    const size_t at = t.find(p.words);
    if (at == std::string::npos || at == 0) continue;
    Kind kind = p.kind;
    // "ist heute vor" also says a wedding day; only a death is a remembrance.
    if (kind == Kind::REMEMBRANCE && !contains(t, "gestorben") && !contains(t, "verstorben") &&
        !contains(t, "verstarb") && !contains(t, "died"))
      continue;
    e.kind = kind;
    e.years = number_after(t, at);
    copy_name(e.name, t.substr(0, at).c_str());
    return;
  }
  // "Geburtstag Ralf", "Todestag Oma": the kind from a word, the name the rest.
  if (contains(t, "Todestag") || contains(t, "gestorben") || contains(t, "verstorben")) e.kind = Kind::REMEMBRANCE;
  else if (contains(t, "Geburtstag") || contains(t, "Birthday") || contains(t, "birthday")) e.kind = Kind::BIRTHDAY;
  else e.kind = Kind::OTHER;
  e.years = -1;
  copy_name(e.name, t.c_str());
  if (e.kind != Kind::OTHER) {
    for (const char *word : {"Geburtstag von ", "Todestag von ", "Geburtstag ", "Todestag ", "Birthday "})
      if (t.rfind(word, 0) == 0) {
        copy_name(e.name, t.c_str() + strlen(word));
        break;
      }
  }
}

// The day of "2026-12-26" or "2026-12-26T00:00:00+01:00", INT32_MIN for none.
static int32_t day_of(const char *start) {
  int y = 0, m = 0, d = 0;
  if (!start || sscanf(start, "%4d-%2d-%2d", &y, &m, &d) != 3 || m < 1 || m > 12 || d < 1 || d > 31) return INT32_MIN;
  return civil_days(y, static_cast<unsigned>(m), static_cast<unsigned>(d));
}

// "08:00" of "2026-12-07T08:00:00+01:00", empty for a day without a time.
static std::string clock_of(const char *when) {
  if (!when || strlen(when) < 16 || when[10] != 'T') return "";
  return std::string(when + 11, 5);
}

// An event's time: "08:00 - 09:00", "08:00" without an end, empty for a whole day.
static void set_time(Event &e, const char *start, const char *end) {
  const std::string from = clock_of(start), to = clock_of(end);
  const std::string time = from.empty() ? "" : to.empty() ? from : from + " - " + to;
  strncpy(e.time, time.c_str(), sizeof(e.time) - 1);
  e.time[sizeof(e.time) - 1] = '\0';
}

// The events of an answer to calendar.get_events from today on, added to `events`; the new count.
// {"re", "ok": true, "result": {"calendar.x": {"events": [{"start": "2026-12-26", "summary": "..."}, ...]}}}
static int read_answer(JsonObjectConst message, int32_t today, Event *events, int count, int most, int32_t only = 0) {
  for (JsonPairConst calendar : message["result"].as<JsonObjectConst>()) {
    for (JsonObjectConst ev : calendar.value()["events"].as<JsonArrayConst>()) {
      if (count >= most) return count;
      const int32_t day = day_of(ev["start"] | "");
      if (day == INT32_MIN || day < today || (only && day != only)) continue;
      Event &e = events[count];
      read_title(ev["summary"] | "", e);
      if (!e.name[0]) continue;
      e.day = day;
      e.time[0] = '\0';
      // An appointment of the calendar keeps its time ("08:00 - 09:00"); a birthday is a whole day.
      if (e.kind == Kind::OTHER) set_time(e, ev["start"] | "", ev["end"] | "");
      ++count;
    }
  }
  return count;
}

// Today's appointments of an answer to calendar.get_events, added to `events`: the title whole and the time.
static int read_appointments(JsonObjectConst message, int32_t day, Event *events, int count, int most) {
  for (JsonPairConst calendar : message["result"].as<JsonObjectConst>()) {
    for (JsonObjectConst ev : calendar.value()["events"].as<JsonArrayConst>()) {
      if (count >= most) return count;
      const char *start = ev["start"] | "";
      if (day_of(start) != day) continue;
      Event &e = events[count];
      copy_name(e.name, printable(ev["summary"] | "").c_str());
      if (!e.name[0]) continue;
      e.kind = Kind::APPOINTMENT;
      e.day = day;
      e.years = -1;
      set_time(e, start, ev["end"] | "");
      ++count;
    }
  }
  return count;
}

// "turns 40", "would be 92", "2 years since passing"; the word for the day without a year.
static std::string what_text(const tessera::Plugin *plugin, const Event &e) {
  switch (e.kind) {
    case Kind::BIRTHDAY:
      return e.years > 0 ? tessera::format(plugin->text("turns"), e.years) : std::string(plugin->text("birthday"));
    case Kind::DEPARTED_BIRTHDAY:
      return e.years > 0 ? tessera::format(plugin->text("would_turn"), e.years) : std::string(plugin->text("birthday"));
    case Kind::REMEMBRANCE:
      return e.years > 0 ? tessera::format(plugin->text("since_passing"), e.years)
                         : std::string(plugin->text("remembrance"));
    case Kind::APPOINTMENT:
      return e.time[0] ? std::string(e.time) : std::string(plugin->text("all_day"));
    case Kind::OTHER:
    default:
      return e.time;  // an appointment of the tile's calendar: its time, nothing for a whole day
  }
}

static std::string with_name(std::string text, const char *name) {
  const std::string mark = "{name}";
  const size_t at = text.find(mark);
  if (at != std::string::npos) text.replace(at, mark.size(), name);
  return text;
}

// The whole sentence on one line: "Toni feiert den 40. Geburtstag", "Mutti ist vor 24 Jahren gestorben",
// "Augenarzt, 08:00 - 09:00".
static std::string sentence_text(const tessera::Plugin *plugin, const Event &e) {
  switch (e.kind) {
    case Kind::BIRTHDAY:
      return e.years > 0 ? with_name(tessera::format(plugin->text("sentence_turns"), e.years), e.name)
                         : with_name(plugin->text("sentence_birthday"), e.name);
    case Kind::DEPARTED_BIRTHDAY:
      return e.years > 0 ? with_name(tessera::format(plugin->text("sentence_would_turn"), e.years), e.name)
                         : with_name(plugin->text("sentence_birthday"), e.name);
    case Kind::REMEMBRANCE:
      return e.years > 0 ? with_name(tessera::format(plugin->text("sentence_since_passing"), e.years), e.name)
                         : with_name(plugin->text("sentence_remembrance"), e.name);
    default:
      return e.time[0] ? std::string(e.name) + ", " + e.time : std::string(e.name);
  }
}

static theme::Role mark_of(Kind kind) {
  switch (kind) {
    case Kind::BIRTHDAY: return theme::MARK_AMBER;
    case Kind::OTHER:
    case Kind::APPOINTMENT: return theme::MARK_BLUE;
    default: return theme::MARK_PURPLE;
  }
}

// Today on the screen's calendar, and its year; false while the clock is not set.
static bool today_of(uint32_t epoch, int32_t &today, int &year, int *hour = nullptr) {
  if (!epoch) return false;
  const tessera::LocalTime now = tessera::local_time(epoch);
  today = civil_days(now.year, static_cast<unsigned>(now.month), static_cast<unsigned>(now.day));
  year = now.year;
  if (hour) *hour = now.hour;
  return true;
}

// Ask Home Assistant, through the app, for a calendar's events of the coming days; 0 when it could not be sent.
static uint32_t ask_events(const tessera::Plugin *plugin, const char *calendar, int days) {
  JsonDocument request;
  request["ask"] = "call_service:calendar.get_events";
  request["data"]["entity_id"] = calendar;
  request["data"]["duration"]["days"] = days;
  return tessera::send(plugin, request.as<JsonObjectConst>());
}

// ---- The tile ----

class UpcomingTile : public tessera::Tile {
 public:
  explicit UpcomingTile(Birthdays *plugin) : plugin_(plugin) {}
  ~UpcomingTile() override { plugin_->detach(this); }

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    slot_.tile = c.tile;
    slot_.departed_birthdays = c.options["departed_birthdays"] | true;
    slot_.remembrance = c.options["remembrance"] | true;
    for (JsonVariantConst line : c.options["people"].as<JsonArrayConst>()) {
      if (slot_.count >= MAX_PEOPLE) break;
      const char *text = line | "";
      if (parse_person(text, slot_.people[slot_.count])) ++slot_.count;
    }
    const char *appointments = c.options["appointments"] | "";
    if (strncmp(appointments, "calendar.", 9) == 0)
      strncpy(slot_.appointments, appointments, sizeof(slot_.appointments) - 1);
    if (c.entity && strncmp(c.entity, "calendar.", 9) == 0) {
      strncpy(slot_.calendar, c.entity, sizeof(slot_.calendar) - 1);
      plugin_->attach(this);
    }
    plugin_->remember(slot_);
    sentence_ = strcmp(c.options["style"] | "lines", "sentence") == 0;
    dates_ = c.options["dates"] | false;

    // A row: a mark, the name, what (turns 40) under it, and when on the right. Two lines of text per row; one with
    // the whole sentence.
    const int name_h = ui::line_height(Font::BODY_LARGE), what_h = sentence_ ? 0 : ui::line_height(Font::BODY);
    const int gap = ui::px(ui::large() ? 10 : 6);
    // The tile's name from the editor ("Birthdays") over the rows, when the tile has one and room for it.
    const char *title = c.name ? c.name : "";
    const int head = *title ? ui::line_height(Font::TITLE) + gap : 0;
    rows_ = std::min(MAX_ROWS, (height_ - head + gap) / (name_h + what_h + gap));
    if (head && rows_ >= 2) {
      top_ = head;
      title_ = ui::label(c.parent, Font::TITLE, theme::INK);
      lv_obj_set_size(title_, width_, ui::line_height(Font::TITLE));
      lv_obj_set_pos(title_, 0, 0);
      ui::set_text(title_, title);
    } else {
      rows_ = std::min(MAX_ROWS, (height_ + gap) / (name_h + what_h + gap));
    }
    // A tile that holds fewer than two rows shows the next one large instead.
    hero_ = rows_ < 2;
    if (hero_) {
      rows_ = 0;
      hero_name_ = ui::label(c.parent, Font::TITLE, theme::INK);
      lv_obj_set_width(hero_name_, width_);
      hero_what_ = ui::label(c.parent, Font::HEADLINE, theme::INK);
      lv_obj_set_width(hero_what_, width_);
      hero_when_ = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_width(hero_when_, width_);
    }
    const int dot = ui::px(ui::large() ? 10 : 7);
    mark_w_ = dot + ui::px(8);
    for (int i = 0; i < rows_; ++i) {
      Row &r = row_[i];
      r.y = top_ + i * (name_h + what_h + gap);
      r.mark = ui::block(c.parent, theme::ACCENT);
      lv_obj_set_size(r.mark, dot, dot);
      lv_obj_set_style_radius(r.mark, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_pos(r.mark, 0, r.y + (name_h - dot) / 2);
      r.name = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
      lv_obj_set_pos(r.name, mark_w_, r.y);
      if (!sentence_) {
        r.what = ui::label(c.parent, Font::BODY, theme::MUTED);
        lv_obj_set_pos(r.what, mark_w_, r.y + name_h);
        lv_obj_set_size(r.what, std::max(1, width_ - mark_w_), what_h);
      }
      r.when = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_style_text_align(r.when, LV_TEXT_ALIGN_RIGHT, 0);
    }
    note_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_width(note_, width_);
    lv_obj_set_pos(note_, 0, (height_ - ui::line_height(Font::BODY)) / 2);
  }

  // The calendar's next event changed (a new day, an event added in Home Assistant): ask for the list again.
  void on_state(JsonObjectConst data) override {
    if (!slot_.calendar[0]) return;
    const char *message = data["attributes"]["message"] | "";
    const uint32_t start = data["attributes"]["start_time"] | 0u;
    if (start != last_start_ || strncmp(message, last_message_, sizeof(last_message_) - 1) != 0) {
      last_start_ = start;
      strncpy(last_message_, message, sizeof(last_message_) - 1);
      ask();
    }
  }

  void on_tick(uint32_t epoch) override {
    int32_t today = 0;
    int year = 0;
    if (!today_of(epoch, today, year)) return;  // the screen's clock is not set yet
    if (slot_.calendar[0] && (asked_day_ != today || (!answered_ && millis() - asked_ms_ > 60000))) ask(today);
    if (today == painted_day_) return;          // what it shows changes at midnight, or with a new answer
    painted_day_ = today;
    count_ = gather(slot_, today, year, events_, 0);
    for (int i = 0; i < calendar_count_ && count_ < MAX_EVENTS; ++i)
      if (calendar_[i].day >= today) events_[count_++] = calendar_[i];
    sort_events(events_, count_);
    paint(today);
  }

  void on_theme() override {
    if (title_) ui::set_color(title_, theme::INK);
    painted_day_ = INT32_MIN;  // paint every colour again
    on_tick(tessera::epoch());
  }

  // An answer of the app, handed on by the plugin.
  void answer(JsonObjectConst message) {
    if (!asked_ || (message["re"] | 0u) != asked_) return;
    answered_ = true;
    if (!(message["ok"] | false)) {
      failed_ = true;
      ESP_LOGW("birthdays", "calendar.get_events for %s: %s", slot_.calendar, message["error"] | "failed");
    } else {
      failed_ = false;
      int32_t today = 0;
      int year = 0;
      if (!today_of(tessera::epoch(), today, year)) today = 0;
      calendar_count_ = read_answer(message, today, calendar_, 0, MAX_CALENDAR);
    }
    painted_day_ = INT32_MIN;  // paint again on the next tick
    tessera::refresh();
  }

 private:
  struct Row {
    int y = 0;
    lv_obj_t *mark{}, *name{}, *what{}, *when{};
  };

  void ask(int32_t today = INT32_MIN) {
    if (today == INT32_MIN) {
      int year = 0;
      if (!today_of(tessera::epoch(), today, year)) today = INT32_MIN;
    }
    asked_day_ = today;
    asked_ms_ = millis();
    answered_ = false;
    asked_ = ask_events(plugin_, slot_.calendar, CALENDAR_DAYS);
  }

  // "Today", "Tomorrow", "In 3 days" for the coming week, the date after that ("Sat 5 Dec").
  std::string when_text(int32_t days, int32_t day) const {
    if (days == 0) return plugin_->text("today");
    if (days <= 7 && !dates_) return tessera::days_text(days);  // "always the date": the same in every row
    return tessera::date_text(static_cast<uint32_t>(day) * 86400u + 43200u);
  }

  const char *empty_note() const {
    if (!slot_.calendar[0]) return plugin_->text("nobody");
    if (!answered_) return "";
    return plugin_->text(failed_ ? "calendar_failed" : "nothing_coming");
  }

  void paint(int32_t today) {
    ui::set_text(note_, count_ == 0 ? empty_note() : "");
    if (hero_) {
      paint_hero(today);
      return;
    }
    const int when_h = ui::line_height(Font::BODY), name_h = ui::line_height(Font::BODY_LARGE);
    for (int i = 0; i < rows_; ++i) {
      Row &r = row_[i];
      const bool shown = i < count_;
      lv_obj_set_style_opa(r.mark, shown ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
      if (!shown) {
        ui::set_text(r.name, "");
        if (r.what) ui::set_text(r.what, "");
        ui::set_text(r.when, "");
        continue;
      }
      const Event &e = events_[i];
      const int32_t days = e.day - today;
      lv_obj_set_style_bg_color(r.mark, ui::color(mark_of(e.kind)), 0);
      const std::string when = when_text(days, e.day);
      const int when_w = std::min(width_ / 2, ui::text_width(when, Font::BODY) + ui::px(2));
      lv_obj_set_size(r.when, when_w, when_h);
      lv_obj_set_pos(r.when, width_ - when_w, r.y + (name_h - when_h) / 2);
      ui::set_text(r.when, when);
      lv_obj_set_size(r.name, std::max(1, width_ - mark_w_ - when_w - ui::px(6)), name_h);
      ui::set_text(r.name, sentence_ ? sentence_text(plugin_, e) : std::string(e.name));
      // Today's birthday stands out in the accent; a day of remembrance stays quiet.
      if (days == 0 && e.kind == Kind::BIRTHDAY) {
        ui::set_tone(r.name, tessera::Tone::ACCENT, theme::INK);
        ui::set_tone(r.when, tessera::Tone::ACCENT, theme::MUTED);
      } else {
        ui::set_color(r.name, theme::INK);
        ui::set_color(r.when, theme::MUTED);
      }
      if (r.what) {
        ui::set_color(r.what, theme::MUTED);
        ui::set_text(r.what, what_text(plugin_, e));
      }
    }
  }

  // The next day alone: the name, what (turns 40) as large as fits, and when.
  void paint_hero(int32_t today) {
    if (count_ == 0) {
      ui::set_text(hero_name_, "");
      ui::set_text(hero_what_, "");
      ui::set_text(hero_when_, "");
      return;
    }
    const Event &e = events_[0];
    const int32_t days = e.day - today;
    const std::string what = what_text(plugin_, e), when = when_text(days, e.day);
    const int name_h = ui::line_height(Font::TITLE), when_h = ui::line_height(Font::BODY);
    const int room = height_ - name_h - when_h;
    Font face = Font::BODY;
    for (Font f : {Font::HEADLINE, Font::TITLE, Font::BODY_LARGE, Font::BODY})
      if (ui::text_width(what, f) <= width_ && ui::line_height(f) <= room) {
        face = f;
        break;
      }
    ui::set_font(hero_what_, face);
    const int what_h = what.empty() ? 0 : ui::line_height(face);
    // The lines together in the middle of the card.
    const int top = std::max(0, (height_ - name_h - what_h - when_h) / 2);
    lv_obj_set_pos(hero_name_, 0, top);
    lv_obj_set_pos(hero_what_, 0, top + name_h);
    lv_obj_set_pos(hero_when_, 0, top + name_h + what_h);
    ui::set_text(hero_name_, e.name);
    ui::set_text(hero_what_, what);
    ui::set_text(hero_when_, when);
    ui::set_color(hero_name_, theme::INK);
    if (days == 0 && e.kind == Kind::BIRTHDAY) {
      ui::set_tone(hero_what_, tessera::Tone::ACCENT, theme::INK);
    } else {
      ui::set_color(hero_what_, theme::INK);
    }
    ui::set_color(hero_when_, theme::MUTED);
  }

  Birthdays *plugin_;
  int width_ = 0, height_ = 0, mark_w_ = 0, rows_ = 0, top_ = 0;
  bool hero_ = false, sentence_ = false, dates_ = false, answered_ = false, failed_ = false;
  Slot slot_;
  Event events_[MAX_EVENTS];
  int count_ = 0;
  Event calendar_[MAX_CALENDAR];
  int calendar_count_ = 0;
  uint32_t asked_ = 0, asked_ms_ = 0, last_start_ = 0;
  char last_message_[48] = "";
  int32_t asked_day_ = INT32_MIN, painted_day_ = INT32_MIN;
  Row row_[MAX_ROWS];
  lv_obj_t *hero_name_{}, *hero_what_{}, *hero_when_{}, *note_{}, *title_{};
};

// ---- The popup: today's birthdays and days of remembrance ----

struct Today {
  char name[40];
  std::string what;  // built when the popup is made, gone with it
  Kind kind;
};

class TodayPopup : public tessera::Popup {
 public:
  TodayPopup(Birthdays *plugin, const Today *items, int count, int more) : plugin_(plugin), count_(count), more_(more) {
    for (int i = 0; i < count; ++i) items_[i] = items[i];
  }

  void open(const tessera::PopupContext &c) override {
    // First row: a disc in the colour of the day (amber when someone has a birthday), the title beside it, the close
    // key on the right.
    bool any_birthday = false, any_day = false;
    for (int i = 0; i < count_; ++i) {
      any_birthday |= items_[i].kind == Kind::BIRTHDAY;
      any_day |= items_[i].kind != Kind::APPOINTMENT && items_[i].kind != Kind::OTHER;
    }
    disc_ = ui::block(c.parent, any_birthday ? theme::MARK_AMBER : any_day ? theme::MARK_PURPLE : theme::MARK_BLUE);
    lv_obj_set_size(disc_, c.key, c.key);
    lv_obj_set_style_radius(disc_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_pos(disc_, 0, 0);
    icon_ = ui::label(c.parent, Font::ICON_SMALL, theme::ON_ACCENT);
    ui::set_text(icon_, ui::icon(any_day && !any_birthday ? 0xF024A : 0xF00ED));  // flower, calendar
    lv_obj_set_size(icon_, c.key, ui::line_height(Font::ICON_SMALL));
    lv_obj_set_style_text_align(icon_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(icon_, 0, (c.key - ui::line_height(Font::ICON_SMALL)) / 2);
    const int title_x = c.key + ui::px(10);
    title_ = ui::label(c.parent, Font::HEADLINE, theme::INK);
    lv_obj_set_size(title_, std::max(1, c.width - title_x - c.corner), ui::line_height(Font::HEADLINE));
    lv_obj_set_pos(title_, title_x, (c.key - ui::line_height(Font::HEADLINE)) / 2);
    ui::set_text(title_, plugin_->text("today"));

    // A row per person: the mark, the name, and what the day is under it.
    int y = std::max(c.key, ui::line_height(Font::HEADLINE)) + ui::px(14);
    const int name_h = ui::line_height(Font::TITLE), what_h = ui::line_height(Font::BODY_LARGE);
    const int dot = ui::px(ui::large() ? 12 : 8), x = dot + ui::px(10), gap = ui::px(ui::large() ? 12 : 8);
    for (int i = 0; i < count_; ++i) {
      const bool has_what = !items_[i].what.empty();
      if (y + name_h + (has_what ? what_h : 0) > c.height) break;
      auto *mark = ui::block(c.parent, mark_of(items_[i].kind));
      lv_obj_set_size(mark, dot, dot);
      lv_obj_set_style_radius(mark, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_pos(mark, 0, y + (name_h - dot) / 2);
      auto *name = ui::label(c.parent, Font::TITLE, theme::INK);
      lv_obj_set_size(name, std::max(1, c.width - x), name_h);
      lv_obj_set_pos(name, x, y);
      ui::set_text(name, items_[i].name);
      if (has_what) {
        auto *what = ui::label(c.parent, Font::BODY_LARGE, theme::MUTED);
        lv_obj_set_size(what, std::max(1, c.width - x), what_h);
        lv_obj_set_pos(what, x, y + name_h);
        ui::set_text(what, items_[i].what);
      }
      y += name_h + (has_what ? what_h : 0) + gap;
    }
    if (more_ > 0 && y + ui::line_height(Font::BODY) <= c.height) {
      auto *more = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_size(more, std::max(1, c.width - x), ui::line_height(Font::BODY));
      lv_obj_set_pos(more, x, y);
      ui::set_text(more, tessera::format(plugin_->text("more"), more_));
    }
  }

  void on_tap() override { tessera::close_popup(plugin_); }

 private:
  Birthdays *plugin_;
  Today items_[POPUP_ROWS];
  int count_, more_;
  lv_obj_t *disc_{}, *icon_{}, *title_{};
};

// ---- The plugin ----

void Birthdays::setup() {
  add_tile("upcoming", [this]() { return new UpcomingTile(this); });
  shown_pref_ = global_preferences->make_preference<int32_t>(fnv1_hash("birthdays_popup_shown"));
  if (!shown_pref_.load(&shown_day_)) shown_day_ = 0;
}

void Birthdays::remember(const Slot &slot) {
  for (Slot &s : slots_)
    if (s.tile == slot.tile) {
      s = slot;
      return;
    }
  if (slots_.size() < 4) slots_.push_back(slot);
}

void Birthdays::attach(UpcomingTile *tile) {
  if (std::find(tiles_.begin(), tiles_.end(), tile) == tiles_.end()) tiles_.push_back(tile);
}

void Birthdays::detach(UpcomingTile *tile) {
  tiles_.erase(std::remove(tiles_.begin(), tiles_.end(), tile), tiles_.end());
}

void Birthdays::on_message(JsonObjectConst message) {
  const uint32_t re = message["re"] | 0u;
  for (int i = 0; i < 4 && waiting_ > 0; ++i)
    if (asked_[i] && asked_[i] == re) {
      asked_[i] = 0;
      if (message["ok"] | false) {
        tessera::List<Event> found(MAX_CALENDAR);  // in PSRAM: the loop's stack is small
        const int n = asked_appointments_[i]
                          ? read_appointments(message, popup_day_, found.data(), 0, MAX_CALENDAR)
                          : read_answer(message, popup_day_, found.data(), 0, MAX_CALENDAR, popup_day_);
        for (int j = 0; j < n; ++j) popup_events_.push_back(found[j]);
      }
      if (--waiting_ == 0) finish_popup();
      return;
    }
  for (UpcomingTile *tile : tiles_) tile->answer(message);
}

void Birthdays::on_interval(uint32_t now_ms) {
  if (waiting_ > 0 && now_ms - asked_ms_ > 15000) {  // a calendar that does not answer: show what there is
    waiting_ = 0;
    finish_popup();
  }
  if (now_ms - checked_ms_ < 10000 && checked_ms_) return;  // a look every ten seconds is enough
  checked_ms_ = now_ms;
  if (!popup_ || !popup_->state || dark_ || slots_.empty() || waiting_ > 0 || tessera::popup_shown(this)) return;
  int32_t today = 0;
  int year = 0, hour = 0;
  if (!today_of(tessera::epoch(), today, year, &hour) || today == shown_day_) return;
  const int from = popup_hour_ && !std::isnan(popup_hour_->state) ? static_cast<int>(popup_hour_->state) : 8;
  if (hour < from) return;
  start_popup(today, year);
}

// Today's days of the people typed in, and a question to each calendar for today's events; the popup when all answered.
void Birthdays::start_popup(int32_t today, int year) {
  shown_day_ = today;  // also a day without anyone: nothing to look for again until tomorrow
  shown_pref_.save(&shown_day_);
  popup_day_ = today;
  popup_year_ = year;
  popup_events_.clear();
  tessera::List<Event> events(MAX_EVENTS);  // in PSRAM: the loop's stack is small
  for (const Slot &s : slots_) {
    const int n = gather(s, today, year, events.data(), 0);
    for (int i = 0; i < n; ++i)
      if (events[i].day == today) popup_events_.push_back(events[i]);
  }
  waiting_ = 0;
  asked_ms_ = millis();
  // Each calendar once, of birthdays or of appointments, at most four.
  char asked[4][64] = {};
  auto ask = [&](const char *calendar, bool appointments) {
    if (!calendar[0] || waiting_ >= 4) return;
    for (int i = 0; i < waiting_; ++i)
      if (strcmp(asked[i], calendar) == 0) return;
    const uint32_t re = ask_events(this, calendar, 1);
    if (!re) return;
    strncpy(asked[waiting_], calendar, 63);
    asked_appointments_[waiting_] = appointments;
    asked_[waiting_++] = re;
  };
  for (const Slot &s : slots_) ask(s.calendar, false);
  for (const Slot &s : slots_) ask(s.appointments, true);
  if (waiting_ == 0) finish_popup();
}

// The popup with today's people, each once.
void Birthdays::finish_popup() {
  for (uint32_t &a : asked_) a = 0;
  Today items[POPUP_ROWS];
  int count = 0, more = 0;
  sort_events(popup_events_.data(), static_cast<int>(popup_events_.size()));
  for (size_t i = 0; i < popup_events_.size(); ++i) {
    const Event &e = popup_events_[i];
    bool seen = false;
    for (size_t j = 0; j < i; ++j)
      seen |= strcmp(popup_events_[j].name, e.name) == 0 && popup_events_[j].kind == e.kind &&
              strcmp(popup_events_[j].time, e.time) == 0;
    if (seen) continue;
    if (count == POPUP_ROWS) {
      ++more;
      continue;
    }
    Today &t = items[count++];
    copy_name(t.name, e.name);
    t.what = what_text(this, e);
    t.kind = e.kind;
  }
  popup_events_.clear();
  if (count == 0) return;
  tessera::show_popup(this, [this, items, count, more]() { return new TodayPopup(this, items, count, more); });
}

bool Birthdays::settings(tessera::SettingsPage &page) {
  page.icon = "\U000F00ED";
  page.toggle(text("setting_popup"), [this]() { return popup_ && popup_->state; },
              [this](bool on) { if (popup_) { if (on) popup_->turn_on(); else popup_->turn_off(); } });
  page.number(text("setting_popup_hour"), 0, 23, 1, "",
              [this]() { return popup_hour_ && !std::isnan(popup_hour_->state) ? static_cast<int>(popup_hour_->state) : 8; },
              [this](int value) {
                if (!popup_hour_) return;
                auto call = popup_hour_->make_call();
                call.set_value(value);
                call.perform();
              });
  return true;
}

}  // namespace esphome::birthdays
