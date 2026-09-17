#pragma once
#include <string>
using namespace std;

class User {
protected:
    string username;
    string password;
public:
    User(const string& username, const string& password);
    virtual void showDashboard() = 0;
    virtual bool checkPassword(const string& attempt) const;
    virtual ~User();
    const string& getUsername() const;
    const string& getPassword() const;
    virtual string getKey() const;
    virtual string toCSV() const;
    static User* fromCSV(const string& line);
};

