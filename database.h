// Storing users, items and claims 
#ifndef DATABASE_H
#define DATABASE_H

#include <fstream>
#include <map>
#include <vector>
#include <algorithm>
#include "utilities.h"
#include "models.h"

const string USERS_FILE  = "users.txt";
const string ITEMS_FILE  = "items.txt";
const string CLAIMS_FILE = "claims.txt";

const int MIN_MATCH_SCORE = 2;

class Database {
private:
    // Used map(tree) instead of vectors or arrays to minimize code
    map<string, Account> accounts;      // key = username value = Account
    map<int, Item> items;               // key = item id value = Item
    map<int, Claim> claims;             // key = claim id value = Claim
    int next_item_id;
    int next_claim_id;

    bool load_accounts() {
        ifstream file(USERS_FILE);
        if (!file) {
            return false;
        }
        string line;
        while (getline(file, line)) {
            vector<string> parts = split(trim(line), '|');
            // Validation Check
            if (parts.size() != 4) {
                continue;
            }
            Account account;
            account.username = parts[0];
            account.password_hash = parts[1];
            account.full_name = parts[2];
            account.role = parts[3];
            accounts[account.username] = account;
        }
        return true;
    }

    void load_items() {
        ifstream file(ITEMS_FILE.c_str());
        string line;
        while (getline(file, line)) {
            vector<string> parts = split(trim(line), '|');
            if (parts.size() != 9) {
                continue;
            }
            Item item;
            try {
                item.id = stoi(parts[0]);
            }
            catch (...) { // Catch all errors
                continue;
            }
            item.type = parts[1];
            item.reporter = parts[2];
            item.name = parts[3];
            item.category = parts[4];
            item.location = parts[5];
            item.description = parts[6];
            item.date = parts[7];
            item.status = parts[8];
            items[item.id] = item;
            next_item_id = item.id + 1;
        }
    }

    void load_claims() {
        ifstream file(CLAIMS_FILE);
        string line;
        while (getline(file, line)) {
            vector<string> parts = split(trim(line), '|');
            if (parts.size() != 6) {
                continue;
            }
            Claim claim;
            try {
                claim.id = stoi(parts[0]);
                claim.lost_id = stoi(parts[1]);
                claim.found_id = stoi(parts[2]);
            }
            catch (...) {
                continue;
            }
            claim.student = parts[3];
            claim.date = parts[4];
            claim.status = parts[5];
            claims[claim.id] = claim;
            next_claim_id = claim.id + 1;
        }
    }

    void save_accounts() {
        ofstream file(USERS_FILE);
        for (auto it = accounts.begin(); it != accounts.end(); ++it) {
            const Account &a = it->second;
            file << a.username << "|" << a.password_hash << "|" << a.full_name << "|" << a.role << "\n";
        }
    }

    void save_items() {
        ofstream file(ITEMS_FILE.c_str());
        for (auto it = items.begin(); it != items.end(); ++it) {
            const Item& i = it->second;
            file << i.id << "|" << i.type << "|" << i.reporter << "|" << i.name << "|"
                 << i.category << "|" << i.location << "|" << i.description << "|"
                 << i.date << "|" << i.status << "\n";
        }
    }

    void save_claims() {
        ofstream file(CLAIMS_FILE.c_str());
        for (map<int, Claim>::iterator it = claims.begin(); it != claims.end(); ++it) {
            const Claim& c = it->second;
            file << c.id << "|" << c.lost_id << "|" << c.found_id << "|"
                 << c.student << "|" << c.date << "|" << c.status << "\n";
        }
    }

    // Puts an item back to MATCHED or REPORTED 
    void refresh_item_status(int item_id) {
        Item &item = items[item_id];
        if (item.status == "CLAIMED" || item.status == "CLOSED") {
            return;
        }
        item.status = "REPORTED"; 
        for (auto it = claims.begin(); it != claims.end(); ++it) {
            const Claim& c = it->second;
            if (c.status == "PENDING" && (c.lost_id == item_id || c.found_id == item_id)) {
                item.status = "MATCHED";
            }
        }
    }

    // Dummy data created on the very first run so the system can be tested at once.
    void seed_demo_data() {
        add_account("admin", "admin123", "System Administrator", "ADMIN");
        add_account("alyan", "1234", "Alyan Arshad", "STUDENT");
        add_account("ebad", "1234", "Ebadullah Shaikh", "STUDENT");

        Item item;
        item.date = today_date();
        item.status = "REPORTED";

        item.type = "LOST";
        item.reporter = "alyan";
        item.name = "Black leather wallet";
        item.category = "Wallets & Cards";
        item.location = "Central Library";
        item.description = "Black leather wallet with student card and bank card";
        add_item(item);

        item.type = "FOUND";
        item.reporter = "ebad";
        item.name = "Wallet";
        item.category = "Wallets & Cards";
        item.location = "Central Library";
        item.description = "Black leather wallet left on second floor table";
        add_item(item);

        item.type = "FOUND";
        item.reporter = "ebad";
        item.name = "Blue umbrella";
        item.category = "Other";
        item.location = "Concordia 1";
        item.description = "Large blue umbrella with wooden handle";
        add_item(item);
    }

public:
    Database() {
        next_item_id = 1;
        next_claim_id = 1;
    }

    void load_all() {
        bool has_users = load_accounts();
        load_items();
        load_claims();
        if (!has_users) {
            seed_demo_data();
        }
    }

    // Accounts 
    bool account_exists(const string &username) {
        return accounts.count(username) > 0;
    }
    void add_account(const string &username, const string &password,
                    const string &full_name, const string &role) {
        Account account;
        account.username = username;
        account.password_hash = simple_hash(password);
        account.full_name = full_name;
        account.role = role;
        accounts[username] = account;
        save_accounts();
    }

    // Returns nullptr when the username does not exist
    Account* find_account(const string &username) {
        auto it = accounts.find(username);
        if (it == accounts.end()) {
            return nullptr;
        }
        return &it->second;
    }

    int count_students() {
        int total = 0;
        for (auto it = accounts.begin(); it != accounts.end(); ++it) {
            if (it->second.role == "STUDENT") {
                total++;
            }
        }
        return total;
    }

    // Items
    int add_item(Item item) {
        item.id = next_item_id;
        next_item_id++;
        items[item.id] = item;
        save_items();
        return item.id;
    }

    Item* get_item(int id) {
        auto it = items.find(id); // items[id] would create a new item if no item with given id exists
        if (it == items.end()) {
            return nullptr;
        }
        return &it->second;
    }

    vector<Item> items_of_type(const string &type) {
        vector<Item> result;
        for (auto it = items.begin(); it != items.end(); ++it) {
            if (it->second.type == type) {
                result.push_back(it->second);
            }
        }
        return result;
    }

    vector<Item> items_by_reporter(const string &username) {
        vector<Item> result;
        for (auto it = items.begin(); it != items.end(); ++it) {
            if (it->second.reporter == username) {
                result.push_back(it->second);
            }
        }
        return result;
    }

    /*  MATCHING ALGORITHM
        Rule 1: category must be the same
        Rule 2: descriptions must share at least one keyword
        Score  = shared keywords + 2 if location is the same
        A pair is a match when score >= MIN_MATCH_SCORE
    */

    int match_score(const Item &lost, const Item &found) {
        if (lost.category != found.category) {
            return 0;
        }
        set<string> lost_words = extract_keywords(lost.name + " " + lost.description);
        set<string> found_words = extract_keywords(found.name + " " + found.description);
        int shared = 0;
        for (auto it = lost_words.begin(); it != lost_words.end(); ++it) {
            if (found_words.count(*it) > 0) {
                shared++;
            }
        }
        if (shared == 0) {
            return 0;
        }
        int score = shared;
        if (lost.location == found.location) {
            score += 2;
        }
        return score;
    }

    // All found items a student is allowed to see (only through their own open lost reports).
    vector<Match> find_matches(const string &username) {
        vector<Match> result;
        for (auto a = items.begin(); a != items.end(); ++a) {
            const Item& lost = a->second;
            if (lost.type != "LOST" || lost.reporter != username) {
                continue;
            }
            if (lost.status == "CLAIMED" || lost.status == "CLOSED") {
                continue;
            }
            for (auto b = items.begin(); b != items.end(); ++b) {
                const Item& found = b->second;
                if (found.type != "FOUND" || found.reporter == username) {
                    continue;
                }
                if (found.status == "CLAIMED" || found.status == "CLOSED") {
                    continue;
                }
                int score = match_score(lost, found);
                if (score >= MIN_MATCH_SCORE) {
                    Match match;
                    match.lost = lost;
                    match.found = found;
                    match.score = score;
                    result.push_back(match);
                }
            }
        }
        // Best matches first
        for (size_t i = 0; i < result.size(); i++) {
            for (size_t j = 0; j + 1 < result.size() - i; j++) {
                if (result[j].score < result[j + 1].score) {
                    swap(result[j], result[j + 1]);
                }
            }
        }
        return result;
    }

    // CLAIMS
    // Student donot claim an item twice unless rejected
    bool claim_exists(int lost_id, int found_id) {
        for (map<int, Claim>::iterator it = claims.begin(); it != claims.end(); ++it) {
            const Claim& c = it->second;
            if (c.lost_id == lost_id && c.found_id == found_id && c.status != "REJECTED") {
                return true;
            }
        }
        return false;
    }

    int add_claim(int lost_id, int found_id, const string &student) {
        Claim claim;
        claim.id = next_claim_id;
        next_claim_id++;
        claim.lost_id = lost_id;
        claim.found_id = found_id;
        claim.student = student;
        claim.date = today_date();
        claim.status = "PENDING";
        claims[claim.id] = claim;
        items[lost_id].status = "MATCHED";
        items[found_id].status = "MATCHED";
        save_claims();
        save_items();
        return claim.id;
    }

    Claim* get_claim(int id) {
        auto it = claims.find(id);
        if (it == claims.end()) {
            return nullptr;
        }
        return &it->second;
    }

    vector<Claim> claims_with_status(const string &status) {
        vector<Claim> result;
        for (auto it = claims.begin(); it != claims.end(); ++it) {
            if (it->second.status == status) {
                result.push_back(it->second);
            }
        }
        return result;
    }

    vector<Claim> claims_by_student(const string &username) {
        vector<Claim> result;
        for (auto it = claims.begin(); it != claims.end(); ++it) {
            if (it->second.student == username) {
                result.push_back(it->second);
            }
        }
        return result;
    }

    // Admin accepts: both items become CLAIMED, competing claims are rejected.
    void accept_claim(int claim_id) {
        Claim &accepted = claims[claim_id];
        accepted.status = "ACCEPTED";
        items[accepted.lost_id].status = "CLAIMED";
        items[accepted.found_id].status = "CLAIMED";
        for (auto it = claims.begin(); it != claims.end(); ++it) {
            Claim &other = it->second;
            if (other.id == claim_id || other.status != "PENDING") {
                continue;
            }
            if (other.found_id == accepted.found_id || other.lost_id == accepted.lost_id) {
                other.status = "REJECTED";
                refresh_item_status(other.lost_id);
                refresh_item_status(other.found_id);
            }
        }
        save_claims();
        save_items();
    }
    
    // Claim is rejected
    void reject_claim(int claim_id) {
        Claim &claim = claims[claim_id]; //stores claim with the given key=id
        claim.status = "REJECTED";
        refresh_item_status(claim.lost_id);
        refresh_item_status(claim.found_id);
        save_claims();
        save_items();
    }

    // Admin closes the case after the item is handed over
    void close_case(int claim_id) {
        Claim &claim = claims[claim_id];
        claim.status = "CLOSED";
        items[claim.lost_id].status = "CLOSED";
        items[claim.found_id].status = "CLOSED";
        save_claims();
        save_items();
    }
};

#endif