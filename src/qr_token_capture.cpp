#include "qr_token_capture.hpp"
#include <iostream>
#include <ctime>
#include <sstream>
#include <chrono>
#include <functional>
using namespace std;

string QRTokenCapture::generateToken() {
    auto now = chrono::system_clock::now();
    auto time_t = chrono::system_clock::to_time_t(now);
    stringstream ss;
    ss << sessionId << "_" << put_time(localtime(&time_t), "%Y%m%d%H%M%S");
    hash<string> hasher;
    size_t h = hasher(ss.str());
    token = "QR-" + ss.str() + "-" + to_string(h % 100000);
    return token;
}

void QRTokenCapture::validateToken() {
    if (token.empty()) throw runtime_error("Token not generated");
}

void QRTokenCapture::beginSession() {
    generateToken();
    cout << "QR session started, token: " << token << "\n";
}

void QRTokenCapture::captureNext() {
    validateToken();
    cout << "QR scan captured\n";
}

void QRTokenCapture::endSession() {
    cout << "QR session ended\n";
    token.clear();
}

