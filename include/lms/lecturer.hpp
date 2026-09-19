#pragma once
#include "user.hpp"
#include <string>
#include <vector>
using namespace std;

class Course;
class TimeSlot;
class LMS;

class Lecturer : public User {
    friend ostream& operator<<(ostream& os, const Lecturer& l);
private:
    string name;
    string lecturerId;
    vector<Course*> taughtCourses;
    static int lecturerCounter;
public:
    Lecturer(const string& name, const string& username, const string& password);
    void showDashboard() override;
    void viewEnrolmentList(Course& course, LMS& lms);
    void openAttendanceSession(TimeSlot slot);
    ~Lecturer() override;
    const string& getName() const;
    const string& getLecturerId() const;
    string getKey() const override;
    string toCSV() const override;
    static Lecturer* fromCSV(const string& line);
};

