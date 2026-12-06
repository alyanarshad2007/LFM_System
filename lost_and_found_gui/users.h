// User Class containing Student and Admin
// Student and Admin gets different views

#ifndef USERS_H
#define USERS_H
#include <string>
using namespace std;

// Parent Class (USER)
class User {
protected:
    string username;
    string full_name;
public:
    // Constructor
    User(const string &user_name, const string &name) {
        username = user_name;
        full_name = name;
    }
    // Destructor
    virtual ~User() {}
    // Getters
    string get_username() const {
        return username;
    }
    string get_full_name() const {
        return full_name;
    }
    // Virtual Functions, Student and Admin has their own functions defined
    virtual string role() const = 0;
    virtual bool can(const string& action) const = 0;
};

// Daughter Class (STUDENT)
class Student : public User {
public:
    // Constructor
    Student(const string &user_name, const string &name) : User(user_name, name) {}
    // Methods
    string role() const {
        return "STUDENT";
    }
    bool can(const string& action) const {
        return action == "report" || action == "claim" || action == "view_matches";
    }
};

// Daughter Class (ADMIN)
class Admin : public User {
public:
    // Constructor
    Admin(const string &user_name, const string &name) : User(user_name, name) {}
    // Methods
    string role() const {
        return "ADMIN";
    }
    bool can(const string& action) const {
        return action == "view_all" || action == "review" || action == "close";
    }
};

#endif