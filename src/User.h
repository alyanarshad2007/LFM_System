#pragma once
#include <sstream>
#include <string>

class User {
    int userId = 0;
    std::string username, password;
    bool admin = false;   // true = admin, false = student

public:
    // Constructor
    User() = default;
    User(int userId, std::string username,
         std::string password, bool admin) :
         userId(userId), username(username),
        password(password), admin(admin) {}

    // Getters
    int getId() const { 
        return userId; 
    }
    std::string getUserName() const { 
        return username; 
    }
    bool isAdmin() const { 
        return admin; 
    }
    bool checkPassword(std::string attempt) const {
        return attempt == password;
    }

    // Save to one line of text
    std::string toCSV() const {
        std::ostringstream out;
        out << userId << '|' << username << '|'
            << password << '|' << admin;
        return out.str();
    }

    // Rebuild a User from one line of text
    static User fromCSV(const std::string& line) {
        std::stringstream ss(line);
        std::string f[4];
        for (int i = 0; i < 4; ++i) {
            std::getline(ss, f[i], '|');
        }
        return User(std::stoi(f[0]), f[1], f[2], f[3] == "1");
    }
};