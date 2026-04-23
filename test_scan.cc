#include <cassert>
#include <iostream>
#include "leveldb/db.h"

int main() {
  // Clean up any old test DB
  leveldb::DestroyDB("/tmp/test_scan_db", leveldb::Options());

  leveldb::DB* db;
  leveldb::Options options;
  options.create_if_missing = true;
  leveldb::Status s = leveldb::DB::Open(options, "/tmp/test_scan_db", &db);
  assert(s.ok());

  // Insert key00..key09
  for (int i = 0; i < 10; i++) {
    char key[10], val[10];
    snprintf(key, sizeof(key), "key%02d", i);
    snprintf(val, sizeof(val), "val%02d", i);
    db->Put(leveldb::WriteOptions(), key, val);
  }

  // Test 1: Scan [key03, key07) should return key03,key04,key05,key06
  std::vector<std::pair<std::string, std::string>> result;
  s = db->Scan(leveldb::ReadOptions(), "key03", "key07", &result);
  assert(s.ok());
  assert(result.size() == 4);
  assert(result[0].first == "key03" && result[0].second == "val03");
  assert(result[1].first == "key04" && result[1].second == "val04");
  assert(result[2].first == "key05" && result[2].second == "val05");
  assert(result[3].first == "key06" && result[3].second == "val06");
  std::cout << "Test 1 passed: basic scan [key03, key07)" << std::endl;

  // Test 2: Empty range (start == end)
  s = db->Scan(leveldb::ReadOptions(), "key05", "key05", &result);
  assert(s.ok());
  assert(result.empty());
  std::cout << "Test 2 passed: empty range (start == end)" << std::endl;

  // Test 3: Range with no keys
  s = db->Scan(leveldb::ReadOptions(), "zzz", "zzzz", &result);
  assert(s.ok());
  assert(result.empty());
  std::cout << "Test 3 passed: no keys in range" << std::endl;

  // Test 4: Full scan
  s = db->Scan(leveldb::ReadOptions(), "key00", "key99", &result);
  assert(s.ok());
  assert(result.size() == 10);
  std::cout << "Test 4 passed: full scan returns all 10 keys" << std::endl;

  // Test 5: Scan returns latest value after overwrite
  db->Put(leveldb::WriteOptions(), "key05", "updated");
  s = db->Scan(leveldb::ReadOptions(), "key05", "key06", &result);
  assert(s.ok());
  assert(result.size() == 1);
  assert(result[0].second == "updated");
  std::cout << "Test 5 passed: scan returns latest value after overwrite" << std::endl;

  std::cout << "\nAll Scan tests passed!" << std::endl;
  delete db;
  return 0;
}
