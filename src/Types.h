#pragma once
#include <string>

enum Role { 
    STUDENT, 
    ADMIN 
};
enum ItemType { 
    LOST, 
    FOUND 
};
enum ItemStatus { 
    OPEN, 
    MATCHED, 
    CLAIMED, 
    RETURNED 
};
enum ClaimStatus { 
    PENDING, 
    APPROVED, 
    REJECTED 
};
enum Category { 
    ELECTRONICS, 
    DOCUMENTS, 
    BAGS, 
    KEYS, 
    CLOTHES, 
    OTHER 
};

inline std::string toString(Role r) {
    return r == ADMIN ? "Admin" : "Student";
}

inline std::string toString(ItemType t) {
    return t == LOST ? "LOST" : "FOUND";
}

inline std::string toString(ItemStatus s) {
    switch (s) {
        case OPEN:     
            return "OPEN";
        case MATCHED:  
            return "MATCHED";
        case CLAIMED:  
            return "CLAIMED";
        case RETURNED: 
            return "RETURNED";
        default: 
            return "UNKNOWN";
    }
}

inline std::string toString(ClaimStatus s) {
    switch (s) {
        case PENDING:  
            return "PENDING";
        case APPROVED: 
            return "APPROVED";
        case REJECTED: 
            return "REJECTED";
        default:
            return "UNKNOWN";
    }
}

inline std::string toString(Category c) {
    switch (c) {
        case ELECTRONICS: 
            return "Electronics";
        case DOCUMENTS:   
            return "Documents";
        case BAGS:        
            return "Bags";
        case KEYS:        
            return "Keys";
        case CLOTHES:    
            return "Clothes";
        case OTHER:       
            return "Other";
        default:
            return "Unknown";
    }
}