#pragma once
#include <string>
#include <vector>
#include <iostream>
#include <algorithm>
using namespace std;

class TimeSlot {
    string day;
    string startTime;
    string endTime;
    string location;
public:
    TimeSlot(const string& day, const string& startTime, const string& endTime, const string& location);
    bool operator==(const TimeSlot& other) const;
    const string& getDay() const;
    const string& getStartTime() const;
    const string& getEndTime() const;
    const string& getLocation() const;
    friend ostream& operator<<(ostream& os, const TimeSlot& ts);
};

class Timetable {
    vector<TimeSlot> slots;
public:
    void addSlot(TimeSlot slot);
    void editSlot(TimeSlot slot);
    bool hasClash(TimeSlot slot);
    void display() const;
    const vector<TimeSlot>& getSlots() const;
    void removeSlot(TimeSlot slot);
    void clear();
    friend ostream& operator<<(ostream& os, const Timetable& tt);
};

