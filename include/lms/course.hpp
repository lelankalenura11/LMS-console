#pragma once
#include <string>
#include <vector>
using namespace std;

class TimeSlot;
class Timetable;

class Course {
    friend ostream& operator<<(ostream& os, const Course& c);
protected:
    string code;
    string title;
    int credits;
    int capacity;
    string assigned_lecturer;
    vector<Course*> prerequisites;
    Timetable* timetable;
    vector<string> enrolledStudents;
public:
    Course(const string& code, const string& title, int credits, int capacity);
    virtual void calculateGrading() = 0;
    string getCode() const;
    string getKey() const;
    int getCredits() const;
    int getCapacity() const;
    virtual string toCSV() const;
    static Course* fromCSV(const string& line);
    virtual ~Course();
    void addPrerequisite(Course* course);
    const vector<Course*>& getPrerequisites() const;
    const string& getTitle() const;
    const string& getAssignedLecturer() const;
    void setAssignedLecturer(const string& id);
    Timetable* getTimetable() const;
    void enrollStudent(const string& studentIndex);
    void dropStudent(const string& studentIndex);
    const vector<string>& getEnrolledStudents() const;
    int getCurrentEnrollment() const;
};

class LectureCourse : public Course {
public:
    LectureCourse(const string& code, const string& title, int credits, int capacity);
    void calculateGrading() override;
    string toCSV() const override;
    static Course* fromCSV(const string& line);
};

class LabCourse : public Course {
public:
    LabCourse(const string& code, const string& title, int credits, int capacity);
    void calculateGrading() override;
    string toCSV() const override;
    static Course* fromCSV(const string& line);
};

class ProjectCourse : public Course {
public:
    ProjectCourse(const string& code, const string& title, int credits, int capacity);
    void calculateGrading() override;
    string toCSV() const override;
    static Course* fromCSV(const string& line);
};

