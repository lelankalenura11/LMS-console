#include "user_authentication_engine.hpp"
#include "user.hpp"
using namespace std;

void UserAuthenticationEngine::registerUser(User* user) {
    userStore[user->getUsername()] = user;
}

User* UserAuthenticationEngine::authenticate(const string& username, const string& password) {
    auto it = userStore.find(username);
    if (it != userStore.end() && it->second->checkPassword(password)) {
        return it->second;
    }
    return nullptr;
}

User* UserAuthenticationEngine::findUser(const string& username) {
    auto it = userStore.find(username);
    if (it != userStore.end()) return it->second;
    return nullptr;
}

