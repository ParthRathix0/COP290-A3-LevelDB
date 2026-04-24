#include <cassert>
#include <iostream>
#include "leveldb/db.h"

int main() {
  leveldb::DestroyDB("/tmp/test_dr_db", leveldb::Options());

  leveldb::DB* db;
  leveldb::Options options;
  options.create_if_missing = true;
  leveldb::Status s = leveldb::DB::Open(options, "/tmp/test_dr_db", &db);
  assert(s.ok());

  // Insert key00..key09
  for (int i = 0; i < 10; i++) {
    char key[10], val[10];
    snprintf(key, sizeof(key), "key%02d", i);
    snprintf(val, sizeof(val), "val%02d", i);
    db->Put(leveldb::WriteOptions(), key, val);
  }

  // Test 1: DeleteRange [key03, key07)
  s = db->DeleteRange(leveldb::WriteOptions(), "key03", "key07");
  assert(s.ok());
  std::cout << "Test 1 passed: DeleteRange returned OK" << std::endl;

  // Test 2: Deleted keys should return NotFound
  std::string value;
  for (int i = 3; i < 7; i++) {
    char key[10];
    snprintf(key, sizeof(key), "key%02d", i);
    s = db->Get(leveldb::ReadOptions(), key, &value);
    assert(s.IsNotFound());
  }
  std::cout << "Test 2 passed: deleted keys return NotFound" << std::endl;

  // Test 3: Keys outside range should still exist
  s = db->Get(leveldb::ReadOptions(), "key02", &value);
  assert(s.ok() && value == "val02");
  s = db->Get(leveldb::ReadOptions(), "key07", &value);
  assert(s.ok() && value == "val07");
  std::cout << "Test 3 passed: keys outside range still exist" << std::endl;

  // Test 4: Scan after delete should show 6 remaining keys
  std::vector<std::pair<std::string, std::string>> result;
  s = db->Scan(leveldb::ReadOptions(), "key00", "key99", &result);
  assert(s.ok());
  assert(result.size() == 6);
  std::cout << "Test 4 passed: scan after delete shows 6 keys" << std::endl;

  // Test 5: Can re-insert deleted keys
  db->Put(leveldb::WriteOptions(), "key05", "new_val05");
  s = db->Get(leveldb::ReadOptions(), "key05", &value);
  assert(s.ok() && value == "new_val05");
  std::cout << "Test 5 passed: re-insert after delete works" << std::endl;

  // Test 6: DeleteRange on empty range
  s = db->DeleteRange(leveldb::WriteOptions(), "zzz", "zzzz");
  assert(s.ok());
  std::cout << "Test 6 passed: delete empty range returns OK" << std::endl;

  std::cout << "\nAll DeleteRange tests passed!" << std::endl;
  delete db;
  return 0;
}
