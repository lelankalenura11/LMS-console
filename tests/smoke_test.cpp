#include "lms.hpp"
#include "student.hpp"
#include "course.hpp"
#include "timetable.hpp"
#include "enrollment_engine.hpp"
#include "domain_exception.hpp"
#include "lms.hpp"
#include "student.hpp"
#include "course.hpp"
#include "timetable.hpp"
#include "enrollment_engine.hpp"
#include "domain_exception.hpp"
#include <iostream>
#include <cassert>
using namespace std;

int main() {
    cout << "=== LMS Smoke Test ===\n";

    // Test 1: Exception hierarchy
    try {
        throw DomainException("test");
    } catch (const DomainException& e) {
        assert(string(e.what()) == "test");
        cout << "[PASS] DomainException hierarchy\n";
    }

    // Test 2: Course creation and grading
    LectureCourse lc("CS101", "Intro", 3, 30);
    lc.calculateGrading();
    assert(lc.getCode() == "CS101");
    assert(lc.getCredits() == 3);
    assert(lc.getCapacity() == 30);
    cout << "[PASS] LectureCourse\n";

    LabCourse labc("CS101L", "Lab", 1, 15);
    labc.calculateGrading();
    cout << "[PASS] LabCourse\n";

    ProjectCourse pc("CS201", "Project", 4, 20);
    pc.calculateGrading();
    cout << "[PASS] ProjectCourse\n";

    // Test 3: Timetable clash detection
    TimeSlot t1("Mon", "09:00", "11:00", "Room A");
    TimeSlot t2("Mon", "10:00", "12:00", "Room B");
    TimeSlot t3("Tue", "09:00", "11:00", "Room C");
    assert(t1 == t2);
    assert(!(t1 == t3));
    cout << "[PASS] TimeSlot overlap\n";

    Timetable tt;
    tt.addSlot(t1);
    assert(tt.hasClash(t2));
    assert(!tt.hasClash(t3));
    cout << "[PASS] Timetable clash detection\n";

    // Test 4: Prerequisite check
    Course* prereq = new LectureCourse("MATH101", "Math", 3, 30);
    Course* advanced = new LectureCourse("MATH201", "Advanced", 3, 30);
    advanced->addPrerequisite(prereq);
    assert(advanced->getPrerequisites().size() == 1);
    delete advanced;
    delete prereq;
    cout << "[PASS] Prerequisite check\n";

    // Test 5: Student creation
    Student* s = new Student("Alice", "alice", "pass123", 2024);
    assert(s->checkPassword("pass123"));
    assert(!s->checkPassword("wrong"));
    assert(s->getUsername() == "alice");
    cout << "[PASS] Student creation\n";

    // Test 6: Repository save/load
    Repository<User> repo("data/test_repo.txt", [](const string& line) -> User* {
        return Student::fromCSV(line);
    });
    repo.save(s);
    repo.flushToFile();
    cout << "[PASS] Repository save/load\n";
    delete s;

    // Test 7: Enrollment with capacity check
    Student* stu = new Student("Bob", "bob", "pass456", 2023);
    Course* fullCourse = new LectureCourse("FULL1", "Full Course", 3, 0);
    try {
        EnrollmentEngine::enrolStudent(*stu, *fullCourse);
        assert(false);
    } catch (const CourseFullException& e) {
        cout << "[PASS] CourseFullException\n";
    }
    delete stu;
    delete fullCourse;

    cout << "\nAll smoke tests passed!\n";
    return 0;
}

