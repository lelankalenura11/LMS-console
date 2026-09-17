#pragma once
#include "user.hpp"
#include <string>
#include <vector>
using namespace std;

class Course;
class Timetable;

class Student : public User {
    friend class EnrollmentEngine;
    friend ostream& operator<<(ostream& os, const Student& s);
private:
    string name;
    string index;
    int year;
    Timetable* timetable;
    static int studentCounter;
    vector<Course*> enrolledCourses;
public:
    Student(const string& name, const string& username, const string& password, int year);
    void showDashboard() override;
    void enrol(Course& course);
    void drop(Course& course);
    void viewTimetable();
    ~Student() override;
    const string& getName() const;
    const string& getIndex() const;
    int getYear() const;
    const vector<Course*>& getEnrolledCourses() const;
    Timetable* getTimetable() const;
    string getKey() const override;
    string toCSV() const override;
    static Student* fromCSV(const string& line);
};

