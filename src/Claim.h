#pragma once
#include <sstream>
#include <string>
#include "Types.h"

class Claim {
    int claimId = 0;
    int itemId = 0;        // the found item being claimed
    int claimantId = 0;    // the user claiming it
    std::string proof;     // proof of identification
    ClaimStatus status = PENDING;   // initially all claimed cases are PENDING

public:
    // Constructor
    Claim() = default;
    Claim(int claimId, int itemId, int claimantId, std::string proof) : 
          claimId(claimId), itemId(itemId), claimantId(claimantId),
          proof(proof), status(ClaimStatus::PENDING) {}

    // Getters
    int getId() const { 
        return claimId; 
    }
    int getItemId() const { 
        return itemId; 
    }
    int getClaimantId() const { 
        return claimantId; 
    }
    const std::string& getProof() const { 
        return proof; 
    }
    ClaimStatus getStatus() const { 
        return status; 
    }

    // Setters
    void setStatus(ClaimStatus s) { 
        status = s; 
    }

    // Save the claim as one line of text
    std::string toCSV() const {
        std::ostringstream out;
        out << claimId << '|' << itemId << '|' << claimantId << '|'
            << proof << '|' << static_cast<int>(status);
        return out.str();
    }

    // Rebuild a claim from one line of text
    static Claim fromCSV(const std::string& line) {
        std::stringstream ss(line);
        std::string f[5];
        for (int i = 0; i < 5; ++i) {
            std::getline(ss, f[i], '|');
        }
        Claim c(std::stoi(f[0]), std::stoi(f[1]), std::stoi(f[2]), f[3]);
        c.status = static_cast<ClaimStatus>(std::stoi(f[4]));
        return c;
    }
};