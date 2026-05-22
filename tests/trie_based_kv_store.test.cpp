#include "my_test_lib.hpp"
#include "trie_based_kvstore.hpp"
#include "dbexception.hpp"

#include <iostream>
#include <string>
#include <vector>

using namespace Database;
using namespace std::string_literals;

// --- 1. Basic Basic CRUD Operations ---

TEST(KvStore_BasicPutAndGet) {
    TrieBasedKvStore<std::string, std::string> db;

    db.put("username", "Bhanu");
    db.put("dept"s, "CSE"s);

    ASSERT(db.exists("username") == true);
    ASSERT(db.get("username"s) == "Bhanu");
    ASSERT(db.get("dept"s) == "CSE");
}

TEST(KvStore_OverwriteKey) {
    TrieBasedKvStore<std::string, double> db;

    db.put("version"s, 1.0);
    ASSERT(db.get("version"s) == 1.0);

    // Overwriting the existing key value 
    db.put("version"s, 2.5);
    ASSERT(db.get("version"s) == 2.5);
}

TEST(KvStore_MissingKeyThrows) {
    TrieBasedKvStore<std::string, std::string> db;

    bool caught = false;
    try {
        db.get("ghost_key"s);
    } catch (const DBException& e) {
        caught = true;
    }

    ASSERT(caught == true);
}

// --- 2. Existence & Deletion ---

TEST(KvStore_ExistenceCheck) {
    TrieBasedKvStore<std::string, int> db;

    ASSERT(db.exists("token"s) == false);

    db.put("token"s, 12345);
    ASSERT(db.exists("token"s) == true);
}

TEST(KvStore_DeleteKeys) {
    TrieBasedKvStore<std::string, std::string> db;

    db.put("temp"s, "destroy_me"s);
    ASSERT(db.exists("temp"s) == true);

    db.del("temp"s);
    ASSERT(db.exists("temp"s) == false);

    // Verifying it throws after deletion
    bool caught = false;
    try {
        db.get("temp"s);
    } catch (const DBException& e) {
        caught = true;
    }
    ASSERT(caught == true);
}

// --- 3. Persistent Snapshots & Rollbacks ---

TEST(KvStore_CommitAndRestore) {
    TrieBasedKvStore<std::string, std::string> db;

    db.put("state"s, "Initial State"s);
    int v0 = db.commit(); // Version 0 snapshot

    db.put("state"s, "Modified State"s);
    db.put("extra"s, "Bonus Data"s);
    int v1 = db.commit(); // Version 1 snapshot

    // Confirm changes exist in current state
    ASSERT(db.get("state"s) == "Modified State");
    ASSERT(db.get("extra"s) == "Bonus Data");

    // Rollback to Version 0
    db.restore(v0);
    ASSERT(db.get("state"s) == "Initial State");
    ASSERT(db.exists("extra"s) == false);

    // Rollforward back to Version 1
    db.restore(v1);
    ASSERT(db.get("state"s) == "Modified State");
    ASSERT(db.get("extra"s) == "Bonus Data");
}

TEST(KvStore_InvalidVersionThrows) {
    TrieBasedKvStore<std::string, int> db;
    
    db.put("lucky_number"s, 7);
    db.commit(); // Version 0 created

    bool caught = false;
    try {
        db.restore(999); // Out-of-bounds index
    } catch (const DBException& e) {
        caught = true;
    }

    ASSERT(caught == true);
}

TEST(KvStore_StagingIsolation) {
    TrieBasedKvStore<std::string, std::string> db;

    db.put("profile"s, "Admin"s);
    int v0 = db.commit();

    // Make an uncommitted alteration
    db.put("profile"s, "Guest"s);
    ASSERT(db.get("profile"s) == "Guest");

    // Restoring v0 handles staging branch safely
    db.restore(v0);
    ASSERT(db.get("profile"s) == "Admin");
}

// --- 4. Prefix Overlap & Structural Edge Cases ---

TEST(KvStore_PrefixOverlaps) {
    TrieBasedKvStore<std::string, int> db;

    // "cat" is an explicit prefix substring of "cattle"
    db.put("cat"s, 10);
    db.put("cattle"s, 20);

    ASSERT(db.get("cat"s) == 10);
    ASSERT(db.get("cattle"s) == 20);

    // Delete the longer key, ensure shorter prefix remains fully intact
    db.del("cattle"s);
    ASSERT(db.exists("cat"s) == true);
    ASSERT(db.get("cat"s) == 10);
    ASSERT(db.exists("cattle"s) == false);
}

// --- 5. Alternative Key Types (Serialization) ---

TEST(KvStore_NumericKeyTypes) {
    // Tests if compile-time branching or std::to_string handles integers
    TrieBasedKvStore<int, std::string> db;

    db.put(207401, "Agra Area"s);
    db.put(110001, "Delhi Area"s);

    ASSERT(db.exists(207401) == true);
    ASSERT(db.get(207401) == "Agra Area");
    ASSERT(db.get(110001) == "Delhi Area");
}

int main() {
    MyTester::runAllTests();
    return 0;
}