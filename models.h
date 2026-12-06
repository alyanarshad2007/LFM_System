#ifndef MODELS_H
#define MODELS_H
#include <string>
using namespace std;

// Array of Item Categories
int const CATEGORY_COUNT = 9;
const string CATEGORIES[CATEGORY_COUNT] = {
    "Electronics", "Wallets & Cards", "Keys", "Bags", "Books & Stationery",
    "Clothing", "Jewellery & Watches", "ID Documents", "Other"
};

// Array of Locations
int const LOCATION_COUNT = 15;
const string LOCATIONS[LOCATION_COUNT] = {
    "Central Library", "Concordia 1", "Concordia 2", "South Edge Cafe", "SEECS", "NBS", 
    "S3H", "NLS" , "SMME" , "NICE" ,"Sports Complex", "Hostels", "Parking Area", "Mosque", 
    "Other"
};

// One Account
struct Account {
    string username;
    string password_hash;
    string full_name;
    string role;    // STUDENT or ADMIN     
};

// LOST / FOUND Report
struct Item {
    int id;
    string type;    // LOST or FOUND
    string reporter;    // username of the reporting student
    string name;
    string category;
    string location;
    string description;
    string date;
    string status;
};

// Student claims an Item
struct Claim
{
    int id;
    int lost_id;
    int found_id;
    string student;     // Claimant Student
    string date;
    string status;
};

// Lost and Found items matched
struct Match
{
    Item lost;
    Item found;
    int score;
};

#endif 
