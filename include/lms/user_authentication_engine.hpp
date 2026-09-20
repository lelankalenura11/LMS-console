#pragma once
#include <string>
#include <vector>
#include <map>
using namespace std;

class User;

class UserAuthenticationEngine {
private:
    map<string, User*> userStore;
public:
    void registerUser(User* user);
    User* authenticate(const string& username, const string& password);
    User* findUser(const string& username);
};

