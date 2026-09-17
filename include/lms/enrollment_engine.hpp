#pragma once
#include "student.hpp"
#include "course.hpp"
#include "user.hpp"
#include "domain_exception.hpp"
#include <vector>
using namespace std;

class EnrollmentEngine {
public:
    static void enrolStudent(Student& student, Course& course);
    static void dropStudent(Student& student, Course& course);
};

