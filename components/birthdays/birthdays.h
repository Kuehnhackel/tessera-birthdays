#pragma once
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "esphome/components/number/number.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::birthdays {

// A date as people type it; the year is 0 when it was left out.
struct Date {
  int year = 0, month = 0, day = 0;
  bool valid() const { return month >= 1 && month <= 12 && day >= 1 && day <= 31; }
};

struct Person {
  char name[40] = "";
  Date born, died;
  bool departed = false;
};

enum class Kind : uint8_t { BIRTHDAY, DEPARTED_BIRTHDAY, REMEMBRANCE, OTHER, APPOINTMENT };

// One coming day: of a person typed in, or of an event of the calendar.
struct Event {
  int32_t day = 0;   // days since 1970
  int years = -1;    // the age turned, or the years since passing; -1 when not known
  Kind kind = Kind::BIRTHDAY;
  char name[40] = "";
  char time[16] = "";  // an appointment's "08:00 - 09:00", empty all day
};

static constexpr int MAX_PEOPLE = 16;
static constexpr int MAX_CALENDAR = 32;
static constexpr int MAX_EVENTS = MAX_PEOPLE * 2 + MAX_CALENDAR;

// The people of one Birthdays tile, its two switches and its calendar: the popup reads them while that tile is off
// the glass.
struct Slot {
  int tile = -1;
  bool departed_birthdays = true, remembrance = true;
  int count = 0;
  Person people[MAX_PEOPLE];
  char calendar[64] = "";
  char appointments[64] = "";  // a calendar of appointments for the popup ("calendar.termine")
};

class UpcomingTile;

// The plugin: the tile "upcoming", and a popup on the day itself, behind the switch "Birthday popup".
class Birthdays : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  bool settings(tessera::SettingsPage &page) override;
  void on_interval(uint32_t now_ms) override;
  void on_standby(bool dark) override { dark_ = dark; }
  void on_message(JsonObjectConst message) override;

  void set_popup(switch_::Switch *s) { popup_ = s; }
  void set_popup_hour(number::Number *n) { popup_hour_ = n; }

  // A tile tells the plugin its people and calendar when it is made, and that it is there to hear answers.
  void remember(const Slot &slot);
  void attach(UpcomingTile *tile);
  void detach(UpcomingTile *tile);

 protected:
  void start_popup(int32_t today, int year);
  void finish_popup();

  switch_::Switch *popup_{};
  number::Number *popup_hour_{};
  tessera::List<Slot> slots_;
  tessera::List<UpcomingTile *> tiles_;
  ESPPreferenceObject shown_pref_;
  int32_t shown_day_ = 0;      // the day (days since 1970) the popup last showed
  uint32_t checked_ms_ = 0;
  bool dark_ = false;
  // A popup being made: the calendars asked, and the answers still to come.
  uint32_t asked_[4] = {0, 0, 0, 0};
  bool asked_appointments_[4] = {false, false, false, false};
  int waiting_ = 0;
  uint32_t asked_ms_ = 0;
  int32_t popup_day_ = 0;
  int popup_year_ = 0;
  tessera::List<Event> popup_events_;
};

}  // namespace esphome::birthdays
