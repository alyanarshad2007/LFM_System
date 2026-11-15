#pragma once
#include <sstream>
#include "Types.h"

// The Item to be uploaded
class Item {
    // Item Details
    int itemId = 0;
    ItemType type = LOST;
    std::string title, description, location, date;  // date as "YYYY-MM-DD"
    Category category = OTHER;
    ItemStatus status = OPEN;
    int reporterId = 0;

public:
    // Constructor
    Item() = default;
    //Default status of each item is OPEN
    Item(int itemId, ItemType type, std::string title, std::string description, Category category, 
        std::string location, std::string date, int reporterId) : 
        itemId(itemId), type(type), title(title), description(description), location(location), 
        date(date), category(category), status(ItemStatus::OPEN), reporterId(reporterId) {}

    // Getters
    int getId() const { 
        return itemId; 
    }
    ItemType getType() const {
        return type; 
    }
    std::string getTitle() const { 
        return title; 
    }
    std::string getDescription() const { 
        return description; 
    }
    std::string getLocation() const { 
        return location; 
    }
    std::string getDate() const {
        return date; 
    }
    Category getCategory() const {
        return category; 
    }
    ItemStatus getStatus() const {
        return status; 
    }
    int getReporterId() const { 
        return reporterId; 
    }
    // Setters
    void setStatus(ItemStatus s) {
        status = s; 
    }

    // Display Item
    /*
    void display() const {
    std::cout << "[" << itemId << "] " << toString(type) << " | " << title << "\n"
              << "    Category: " << toString(category)
              << " | Location: " << location << " | Date: " << date << "\n"
              << "    Status: " << toString(status) << "\n"
              << "    " << description << "\n";
    }
    */

    // Convert to/from Text File Prototypes
    std::string toCSV() const {
        std::ostringstream out;
        out << itemId << '|' << static_cast<int>(type) << '|' << title << '|'
            << description << '|' << location << '|' << date << '|'
            << static_cast<int>(category) << '|' << static_cast<int>(status) << '|'
            << reporterId;
        //'|' is used as field separator because descriptions can contain commas
        return out.str();
    }

    static Item fromCSV(const std::string& line) {
        std::stringstream ss(line);
        std::string fItem[9];
        for (int i = 0; i < 9; ++i) {
            std::getline(ss, fItem[i], '|');
        }
        Item item;
        item.itemId = std::stoi(fItem[0]);
        item.type = static_cast<ItemType>(std::stoi(fItem[1]));
        item.title = fItem[2];
        item.description = fItem[3];
        item.location = fItem[4];
        item.date = fItem[5];
        item.category = static_cast<Category>(std::stoi(fItem[6]));
        item.status = static_cast<ItemStatus>(std::stoi(fItem[7]));
        item.reporterId = std::stoi(fItem[8]);
        return item;
    }
};