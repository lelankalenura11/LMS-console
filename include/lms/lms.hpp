#pragma once
#include "repository.hpp"
#include "user.hpp"
#include "course.hpp"
#include "user_authentication_engine.hpp"
#include <string>
#include <vector>
using namespace std;

class LMS {
public:
    Repository<User> users;
    Repository<Course> courses;
    UserAuthenticationEngine authEngine;

    LMS();
    ~LMS();

    void loadData();
    void saveData();
};

