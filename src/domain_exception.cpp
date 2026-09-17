#include "domain_exception.hpp"
using namespace std;

const char* DomainException::what() const noexcept {
    return message.c_str();
}

