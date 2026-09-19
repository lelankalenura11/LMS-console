#pragma once
#include "user.hpp"
#include "lms.hpp"
#include <string>
using namespace std;

class Administrator : public User {
    friend ostream& operator<<(ostream& os, const Administrator& a);
public:
    Administrator(const string& username, const string& password);
    void showDashboard() override;
    void manageUsers(LMS& lms);
    void manageCourses(LMS& lms);
    void generateReports(LMS& lms);
    ~Administrator() override;
    string getKey() const override;
    string toCSV() const override;
    static Administrator* fromCSV(const string& line);
};
