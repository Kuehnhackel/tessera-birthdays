#include "birthdays.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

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
struct Date {
  int year = 0, month = 0, day = 0;
  bool valid() const { return month >= 1 && month <= 12 && day >= 1 && day <= 31; }
};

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

struct Person {
  char name[40] = "";
  Date born, died;
  bool departed = false;
};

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

enum class Kind : uint8_t { BIRTHDAY, DEPARTED_BIRTHDAY, REMEMBRANCE };

struct Event {
  int32_t day = 0;   // days since 1970
  int years = -1;    // the age turned, or the years since passing; -1 without a year
  Kind kind = Kind::BIRTHDAY;
  uint8_t person = 0;
};

static constexpr int MAX_PEOPLE = 16;
static constexpr int MAX_EVENTS = MAX_PEOPLE * 2;
static constexpr int MAX_ROWS = 6;

// ---- The tile ----

class UpcomingTile : public tessera::Tile {
 public:
  explicit UpcomingTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    departed_birthdays_ = c.options["departed_birthdays"] | true;
    remembrance_ = c.options["remembrance"] | true;
    for (JsonVariantConst line : c.options["people"].as<JsonArrayConst>()) {
      if (people_count_ >= MAX_PEOPLE) break;
      const char *text = line | "";
      if (parse_person(text, people_[people_count_])) ++people_count_;
    }

    // A row: a mark, the name, what (turns 40) under it, and when on the right. Two lines of text per row.
    const int name_h = ui::line_height(Font::BODY_LARGE), what_h = ui::line_height(Font::BODY);
    gap_ = ui::px(ui::large() ? 10 : 6);
    row_h_ = name_h + what_h;
    rows_ = std::min(MAX_ROWS, (height_ + gap_) / (row_h_ + gap_));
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
      r.y = i * (row_h_ + gap_);
      r.mark = ui::block(c.parent, theme::ACCENT);
      lv_obj_set_size(r.mark, dot, dot);
      lv_obj_set_style_radius(r.mark, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_pos(r.mark, 0, r.y + (name_h - dot) / 2);
      r.name = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
      lv_obj_set_pos(r.name, mark_w_, r.y);
      r.what = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_pos(r.what, mark_w_, r.y + name_h);
      lv_obj_set_size(r.what, std::max(1, width_ - mark_w_), what_h);
      r.when = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_style_text_align(r.when, LV_TEXT_ALIGN_RIGHT, 0);
    }
    note_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_width(note_, width_);
    lv_obj_set_pos(note_, 0, (height_ - ui::line_height(Font::BODY)) / 2);
  }

  void on_tick(uint32_t epoch) override {
    if (!epoch) return;  // the screen's clock is not set yet
    const tessera::LocalTime now = tessera::local_time(epoch);
    const int32_t today = civil_days(now.year, static_cast<unsigned>(now.month), static_cast<unsigned>(now.day));
    if (today == painted_day_) return;  // what it shows changes only at midnight
    painted_day_ = today;
    gather(today, now.year);
    paint(today);
  }

  void on_theme() override {
    painted_day_ = INT32_MIN;  // paint every colour again on the next tick
    on_tick(tessera::epoch());
  }

 private:
  struct Row {
    int y = 0;
    lv_obj_t *mark{}, *name{}, *what{}, *when{};
  };

  // Every coming day of every person, today first.
  void gather(int32_t today, int year) {
    count_ = 0;
    for (int i = 0; i < people_count_; ++i) {
      const Person &p = people_[i];
      if (!p.departed || departed_birthdays_) add(p.born, today, year, p.departed ? Kind::DEPARTED_BIRTHDAY : Kind::BIRTHDAY, i);
      if (p.departed && remembrance_) add(p.died, today, year, Kind::REMEMBRANCE, i);
    }
    std::sort(events_, events_ + count_, [this](const Event &a, const Event &b) {
      if (a.day != b.day) return a.day < b.day;
      return strcmp(people_[a.person].name, people_[b.person].name) < 0;
    });
  }

  void add(const Date &d, int32_t today, int year, Kind kind, int person) {
    if (count_ >= MAX_EVENTS) return;
    int32_t day = day_in(year, d.month, d.day);
    int y = year;
    if (day < today) day = day_in(++y, d.month, d.day);
    // A remembrance starts the year after the death: the day itself is no anniversary yet.
    if (kind == Kind::REMEMBRANCE && d.year && y <= d.year) {
      y = d.year + 1;
      day = day_in(y, d.month, d.day);
    }
    if (kind != Kind::REMEMBRANCE && d.year && y < d.year) return;  // not born yet
    Event &e = events_[count_++];
    e.day = day;
    e.years = d.year ? y - d.year : -1;
    e.kind = kind;
    e.person = static_cast<uint8_t>(person);
  }

  std::string what_text(const Event &e) const {
    switch (e.kind) {
      case Kind::BIRTHDAY:
        return e.years > 0 ? tessera::format(plugin_->text("turns"), e.years) : std::string(plugin_->text("birthday"));
      case Kind::DEPARTED_BIRTHDAY:
        return e.years > 0 ? tessera::format(plugin_->text("would_turn"), e.years) : std::string(plugin_->text("birthday"));
      case Kind::REMEMBRANCE:
      default:
        return e.years > 0 ? tessera::format(plugin_->text("since_passing"), e.years)
                           : std::string(plugin_->text("remembrance"));
    }
  }

  // "Today", "Tomorrow", "In 3 days" for the coming week, the date after that ("Sat 5 Dec").
  std::string when_text(int32_t days, int32_t day) const {
    if (days == 0) return plugin_->text("today");
    if (days <= 7) return tessera::days_text(days);
    return tessera::date_text(static_cast<uint32_t>(day) * 86400u + 43200u);
  }

  static theme::Role mark_of(Kind kind) {
    return kind == Kind::BIRTHDAY ? theme::MARK_AMBER : theme::MARK_PURPLE;
  }

  void paint(int32_t today) {
    const bool none = count_ == 0;
    ui::set_text(note_, none ? plugin_->text("nobody") : "");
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
        ui::set_text(r.what, "");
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
      ui::set_text(r.name, people_[e.person].name);
      // Today's birthday stands out in the accent; a day of remembrance stays quiet.
      if (days == 0 && e.kind == Kind::BIRTHDAY) {
        ui::set_tone(r.name, tessera::Tone::ACCENT, theme::INK);
        ui::set_tone(r.when, tessera::Tone::ACCENT, theme::MUTED);
      } else {
        ui::set_color(r.name, theme::INK);
        ui::set_color(r.when, theme::MUTED);
      }
      ui::set_color(r.what, theme::MUTED);
      ui::set_text(r.what, what_text(e));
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
    const std::string what = what_text(e), when = when_text(days, e.day);
    const int name_h = ui::line_height(Font::TITLE), when_h = ui::line_height(Font::BODY);
    const int room = height_ - name_h - when_h;
    Font face = Font::BODY;
    for (Font f : {Font::HEADLINE, Font::TITLE, Font::BODY_LARGE, Font::BODY})
      if (ui::text_width(what, f) <= width_ && ui::line_height(f) <= room) {
        face = f;
        break;
      }
    ui::set_font(hero_what_, face);
    const int what_h = ui::line_height(face);
    // The three lines together in the middle of the card.
    const int top = std::max(0, (height_ - name_h - what_h - when_h) / 2);
    lv_obj_set_pos(hero_name_, 0, top);
    lv_obj_set_pos(hero_what_, 0, top + name_h);
    lv_obj_set_pos(hero_when_, 0, top + name_h + what_h);
    ui::set_text(hero_name_, people_[e.person].name);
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

  const tessera::Plugin *plugin_;
  int width_ = 0, height_ = 0, gap_ = 0, row_h_ = 0, mark_w_ = 0, rows_ = 0;
  bool hero_ = false, departed_birthdays_ = true, remembrance_ = true;
  Person people_[MAX_PEOPLE];
  int people_count_ = 0;
  Event events_[MAX_EVENTS];
  int count_ = 0;
  int32_t painted_day_ = INT32_MIN;
  Row row_[MAX_ROWS];
  lv_obj_t *hero_name_{}, *hero_what_{}, *hero_when_{}, *note_{};
};

void Birthdays::setup() {
  add_tile("upcoming", [this]() { return new UpcomingTile(this); });
}

}  // namespace esphome::birthdays
