#include "user.hpp"
#include <sstream>
#include <vector>
using namespace std;

User::User(const string& username, const string& password)
    : username(username), password(password) {}

bool User::checkPassword(const string& attempt) const {
    return password == attempt;
}

User::~User() {}

const string& User::getUsername() const { return username; }
const string& User::getPassword() const { return password; }

string User::getKey() const { return username; }
string User::toCSV() const {
    return "USER," + username + "," + password;
}

User* User::fromCSV(const string& line) {
    istringstream ss(line);
    string token;
    vector<string> fields;
    while (getline(ss, token, ',')) fields.push_back(token);
    if (fields.size() < 3) return nullptr;
    return nullptr;
}

