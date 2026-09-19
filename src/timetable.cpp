#include "timetable.hpp"
#include <iostream>
#include <algorithm>
#include <vector>
using namespace std;

TimeSlot::TimeSlot(const string& day, const string& startTime, const string& endTime, const string& location)
    : day(day), startTime(startTime), endTime(endTime), location(location) {}

bool TimeSlot::operator==(const TimeSlot& other) const {
    if (day != other.day) return false;
    if (startTime >= other.endTime || endTime <= other.startTime) return false;
    return true;
}

const string& TimeSlot::getDay() const { return day; }
const string& TimeSlot::getStartTime() const { return startTime; }
const string& TimeSlot::getEndTime() const { return endTime; }
const string& TimeSlot::getLocation() const { return location; }

ostream& operator<<(ostream& os, const TimeSlot& ts) {
    os << ts.day << " " << ts.startTime << "-" << ts.endTime << " @ " << ts.location;
    return os;
}

void Timetable::addSlot(TimeSlot slot) {
    slots.push_back(slot);
}

void Timetable::editSlot(TimeSlot slot) {
    for (auto& s : slots) {
        if (s.getDay() == slot.getDay() && s.getStartTime() == slot.getStartTime()) {
            s = slot;
            return;
        }
    }
    slots.push_back(slot);
}

bool Timetable::hasClash(TimeSlot slot) {
    for (const auto& s : slots) {
        if (s == slot) return true;
    }
    return false;
}

void Timetable::display() const {
    cout << "=== Timetable ===\n";
    for (const auto& s : slots)
        cout << "  " << s << "\n";
}

const vector<TimeSlot>& Timetable::getSlots() const { return slots; }

void Timetable::removeSlot(TimeSlot slot) {
    slots.erase(remove_if(slots.begin(), slots.end(),
        [&](const TimeSlot& s) { return s == slot; }), slots.end());
}

void Timetable::clear() {
    slots.clear();
}

ostream& operator<<(ostream& os, const Timetable& tt) {
    os << "Timetable[";
    for (size_t i = 0; i < tt.slots.size(); ++i) {
        if (i > 0) os << ", ";
        os << tt.slots[i];
    }
    os << "]";
    return os;
}

