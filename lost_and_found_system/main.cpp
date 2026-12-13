/* 
------------------------------------------------------
Lost & Found Management System
Alyan Arshad & Ebadullah Shaikh
The C++ program is the back end: it mantains the database,
the matching algorithm and the rules. It serves the web
front end in the "public" folder and answers its requests.
Compile on Windows:
g++ -std=c++11 main.cpp -o lost_and_found.exe -lws2_32
-------------------------------------------------------
*/

#include "httplib.h"
#include <mutex>
#include <iostream>
#include "utilities.h"
#include "models.h"
#include "database.h"
#include "users.h"

const int PORT = 8080;

Database db;
mutex db_lock;                          // one request at a time touches the data
map<string, User*> sessions;            // login token -> logged-in user object, Pointer since User is either Student or Admin

// JSON helpers
string json_text(const string &text) {
    string out = "\"";
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        // Browser does not think text ended early or escaped
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (c == '\n') {
            out += "\\n";
        } else if ((unsigned char)c >= 32) {
            out += c;
        }
    }
    out += "\"";
    return out;
}

string item_json(const Item& item, bool show_reporter) {
    string json = "{";
    json += "\"id\":" + to_string(item.id);
    json += ",\"type\":" + json_text(item.type);
    json += ",\"name\":" + json_text(item.name);
    json += ",\"category\":" + json_text(item.category);
    json += ",\"location\":" + json_text(item.location);
    json += ",\"description\":" + json_text(item.description);
    json += ",\"date\":" + json_text(item.date);
    json += ",\"status\":" + json_text(item.status);
    // Only admin sees reporter
    if (show_reporter) {
        json += ",\"reporter\":" + json_text(item.reporter);
    }
    json += "}";
    return json;
}

string claim_json(const Claim& claim, bool show_reporters) {
    Item* lost = db.get_item(claim.lost_id);
    Item* found = db.get_item(claim.found_id);
    string json = "{";
    json += "\"id\":" + to_string(claim.id);
    json += ",\"student\":" + json_text(claim.student);
    json += ",\"date\":" + json_text(claim.date);
    json += ",\"status\":" + json_text(claim.status);
    // Validation Check
    if (lost != nullptr && found != nullptr) {
        json += ",\"lost\":" + item_json(*lost, show_reporters);
        json += ",\"found\":" + item_json(*found, show_reporters);
        json += ",\"score\":" + to_string(db.match_score(*lost, *found));
    }
    json += "}";
    return json;
}

string list_json(const vector<string> &parts) {
    string json = "[";
    for (size_t i = 0; i < parts.size(); i++) {
        if (i > 0) {
            json += ",";
        }
        json += parts[i];
    }
    json += "]";
    return json; 
}

// Request helpers
void reply(httplib::Response &res, int status, const string &json) {
    res.status = status;
    res.set_content(json, "application/json");
}

void reply_error(httplib::Response& res, int status, const string& message) {
    reply(res, status, "{\"error\":" + json_text(message) + "}");
}

string param(const httplib::Request& req, const string& name) {
    return trim(req.get_param_value(name));
}

// Validation Rules
string check_text(const string &value, const string &field, size_t max_length) {
    if (value.empty()) {
        return field + " cannot be empty.";
    }
    if (value.size() > max_length) {
        return field + " is too long (max " + to_string(max_length) + ").";
    }
    if (value.find('|') != string::npos) {
        return field + " cannot contain the '|' character.";
    }
    return "";
}

bool in_list(const string &value, const string list[], int count) {
    for (int i = 0; i < count; i++) {
        if (list[i] == value) {
            return true;
        }
    }
    return false;
}

string new_token() {
    const string hex = "0123456789abcdef";
    string token;
    for (int i = 0; i < 32; i++) {
        token += hex[rand() % 16];
    }
    return token;
}

// Returns the logged-in user, or nullptr. Also checks permission.
User* current_user(const httplib::Request &req, httplib::Response &res, const string &action) {
    string token = req.get_header_value("X-Token");
    map<string, User*>::iterator it = sessions.find(token);
    if (it == sessions.end()) {
        reply_error(res, 401, "Please log in again.");
        return nullptr;
    }
    if (!it->second->can(action)) {
        reply_error(res, 403, "You are not allowed to do that.");
        return nullptr;
    }
    return it->second;
}

bool valid_username(const string &name) {
    if (name.size() < 3 || name.size() > 15) {
        return false;
    }
    for (size_t i = 0; i < name.size(); i++) {
        if (!isalnum((unsigned char)name[i]) && name[i] != '_') {
            return false;
        }
    }
    return true;
}

// MAIN
int main() {
    srand(time(0));
    db.load_all();
    httplib::Server server;
    if (!server.set_mount_point("/", "./public")) {
        cout << "Could not find the 'public' folder. Run the program from the project folder.\n";
        return 1;
    }
    // DROWNDOWN LIST
    server.Get("/api/options", [](const httplib::Request &, httplib::Response &res) {
        vector<string> categories;
        for (int i = 0; i < CATEGORY_COUNT; i++) {
            categories.push_back(json_text(CATEGORIES[i]));
        }
        vector<string> locations;
        for (int i = 0; i < LOCATION_COUNT; i++) {
            locations.push_back(json_text(LOCATIONS[i]));
        }
        reply(res, 200, "{\"categories\":" + list_json(categories) + ",\"locations\":" + list_json(locations) + "}");
    });

    // Registration
    server.Post("/api/register", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        string username = to_lower(param(req, "username"));
        string full_name = param(req, "full_name");
        string password = param(req, "password");
        if (!valid_username(username)) {
            reply_error(res, 400, "Username must be 3-15 letters, digits or underscore.");
            return;
        }
        if (db.account_exists(username)) {
            reply_error(res, 400, "That username is already taken.");
            return;
        }
        string problem = check_text(full_name, "Full name", 40);
        if (problem.empty() && password.size() < 4) {
            problem = "Password must be at least 4 characters.";
        }
        if (problem.empty()) {
            problem = check_text(password, "Password", 30);
        }
        if (!problem.empty()) {
            reply_error(res, 400, problem);
            return;
        }
        db.add_account(username, password, full_name, "STUDENT");
        reply(res, 200, "{\"ok\":true}");
    });

    // LOGIN
    server.Post("/api/login", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        string username = to_lower(param(req, "username"));
        string password = param(req, "password");
        string role = param(req, "role");
        Account* account = db.find_account(username);
        if (account == nullptr || account->password_hash != simple_hash(password) || account->role != role) {
            reply_error(res, 401, "Invalid username or password.");
            return;
        }
        User* user = nullptr;
        if (role == "ADMIN") {
            user = new Admin(account->username, account->full_name);
        } else {
            user = new Student(account->username, account->full_name);
        }
        string token = new_token();
        sessions[token] = user;
        reply(res, 200, "{\"token\":" + json_text(token) + ",\"name\":" + json_text(user->get_full_name())
                        + ",\"role\":" + json_text(user->role()) + "}");
    });
    server.Post("/api/logout", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        string token = req.get_header_value("X-Token");
        map<string, User*>::iterator it = sessions.find(token);
        if (it != sessions.end())
        {
            delete it->second;
            sessions.erase(it);
        }
        reply(res, 200, "{\"ok\":true}");
    });

    // STUDENT 
    server.Post("/api/items", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        User* user = current_user(req, res, "report");
        if (user == nullptr) {
            return;
        }
        Item item;
        item.type = param(req, "type");
        item.reporter = user->get_username();
        item.name = param(req, "name");
        item.category = param(req, "category");
        item.location = param(req, "location");
        item.description = param(req, "description");
        item.date = today_date();
        item.status = "REPORTED";
        string problem = "";
        if (item.type != "LOST" && item.type != "FOUND") {
            problem = "Type must be LOST or FOUND.";
        } else if (!in_list(item.category, CATEGORIES, CATEGORY_COUNT)) {
            problem = "Please choose a category.";
        } else if (!in_list(item.location, LOCATIONS, LOCATION_COUNT)) {
            problem = "Please choose a location.";
        } 
        if (problem.empty()) {
            problem = check_text(item.name, "Item name", 40);
        }
        if (problem.empty()) {
            problem = check_text(item.description, "Description", 120);
        }
        if (!problem.empty()) {
            reply_error(res, 400, problem);
            return;
        }
        int id = db.add_item(item);
        int match_count = 0;
        if (item.type == "LOST") {
            vector<Match> matches = db.find_matches(user->get_username());
            for (size_t i = 0; i < matches.size(); i++) {
                if (matches[i].lost.id == id) {
                    match_count++;
                }
            }
        }
        reply(res, 200, "{\"id\":" + to_string(id) + ",\"matches\":" + to_string(match_count) + "}");
    });

    server.Get("/api/my/items", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        User* user = current_user(req, res, "report");
        if (user == nullptr) {
            return;
        }
        vector<Item> items = db.items_by_reporter(user->get_username());
        vector<string> parts;
        for (size_t i = 0; i < items.size(); i++) {
            parts.push_back(item_json(items[i], false));
        }
        reply(res, 200, list_json(parts));
    });

    // Found items are sent to a student through this route
    server.Get("/api/my/matches", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        User* user = current_user(req, res, "view_matches");
        if (user == nullptr) {
            return;
        }
        vector<Match> matches = db.find_matches(user->get_username());
        vector<string> parts;
        for (size_t i = 0; i < matches.size(); i++) {
            const Match& m = matches[i];
            string json = "{\"lost\":" + item_json(m.lost, false);
            json += ",\"found\":" + item_json(m.found, false);
            json += ",\"score\":" + to_string(m.score);
            json += ",\"claimed\":" + string(db.claim_exists(m.lost.id, m.found.id) ? "true" : "false");
            json += "}";
            parts.push_back(json);
        }
        reply(res, 200, list_json(parts));
    });
    server.Post("/api/claims", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        User* user = current_user(req, res, "claim");
        if (user == nullptr) {
            return;
        }
        int lost_id = atoi(param(req, "lost_id").c_str());
        int found_id = atoi(param(req, "found_id").c_str());
        // The pair must really be one of THIS student's matches.
        bool allowed = false;
        vector<Match> matches = db.find_matches(user->get_username());
        for (size_t i = 0; i < matches.size(); i++) {
            if (matches[i].lost.id == lost_id && matches[i].found.id == found_id) {
                allowed = true;
            }
        }
        if (!allowed) {
            reply_error(res, 400, "This item is not a match for your reports.");
            return;
        } 
        if (db.claim_exists(lost_id, found_id)) {
            reply_error(res, 400, "You have already claimed this item.");
            return;
        }
        int id = db.add_claim(lost_id, found_id, user->get_username());
        reply(res, 200, "{\"id\":" + to_string(id) + "}");
    });

    server.Get("/api/my/claims", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        User* user = current_user(req, res, "claim");
        if (user == nullptr) {
            return;
        }
        vector<Claim> claims = db.claims_by_student(user->get_username());
        vector<string> parts;
        for (size_t i = 0; i < claims.size(); i++) {
            parts.push_back(claim_json(claims[i], false));
        }
        reply(res, 200, list_json(parts));
    });

    // ADMIN
    server.Get("/api/admin/stats", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        if (current_user(req, res, "view_all") == nullptr) {
            return;
        }
        string json = "{";
        json += "\"students\":" + to_string(db.count_students());
        json += ",\"lost\":" + to_string(db.items_of_type("LOST").size());
        json += ",\"found\":" + to_string(db.items_of_type("FOUND").size());
        json += ",\"pending\":" + to_string(db.claims_with_status("PENDING").size());
        json += ",\"accepted\":" + to_string(db.claims_with_status("ACCEPTED").size());
        json += ",\"closed\":" + to_string(db.claims_with_status("CLOSED").size());
        json += "}";
        reply(res, 200, json);
    });
    server.Get("/api/admin/items", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        if (current_user(req, res, "view_all") == nullptr) {
            return;
        }
        vector<Item> items = db.items_of_type(param(req, "type"));
        vector<string> parts;
        for (size_t i = 0; i < items.size(); i++) {
            parts.push_back(item_json(items[i], true));
        }
        reply(res, 200, list_json(parts));
    });
    server.Get("/api/admin/claims", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        if (current_user(req, res, "review") == nullptr) {
            return;
        }
        vector<Claim> claims = db.claims_with_status(param(req, "status"));
        vector<string> parts;
        for (size_t i = 0; i < claims.size(); i++) {
            parts.push_back(claim_json(claims[i], true));
        }
        reply(res, 200, list_json(parts));
    });

    // ACCEPT, REJECT, or CLOSE a CLAIM
    server.Post("/api/admin/claims/action", [](const httplib::Request &req, httplib::Response &res) {
        lock_guard<mutex> guard(db_lock);
        if (current_user(req, res, "review") == nullptr) {
            return;
        }
        int id = atoi(param(req, "claim_id").c_str());
        string action = param(req, "action");
        Claim* claim = db.get_claim(id);
        if (claim == nullptr) {
            reply_error(res, 404, "Claim not found.");
            return;
        }
        if (action == "accept" && claim->status == "PENDING") {
            db.accept_claim(id);
        } else if (action == "reject" && claim->status == "PENDING") {
            db.reject_claim(id);
        } else if (action == "close" && claim->status == "ACCEPTED") {
            db.close_case(id);
        } else {
            reply_error(res, 400, "That action is not possible for this claim.");
            return;
        }
        reply(res, 200, "{\"ok\":true}");
    });

    cout << "Lost & Found server is running.\n";
    cout << "Open http://localhost:" << PORT << " in your browser.\n";
    cout << "Press Ctrl+C to stop.\n";
    server.listen("0.0.0.0", PORT);
    return 0;
}