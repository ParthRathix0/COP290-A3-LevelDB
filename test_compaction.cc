#include <cassert>
#include <iostream>
#include "leveldb/db.h"

int main() {
  leveldb::DestroyDB("/tmp/test_compact_db", leveldb::Options());

  leveldb::DB* db;
  leveldb::Options options;
  options.create_if_missing = true;
  leveldb::Status s = leveldb::DB::Open(options, "/tmp/test_compact_db", &db);
  assert(s.ok());

  // Insert key00..key09
  for (int i = 0; i < 10; i++) {
    char key[10], val[10];
    snprintf(key, sizeof(key), "key%02d", i);
    snprintf(val, sizeof(val), "val%02d", i);
    db->Put(leveldb::WriteOptions(), key, val);
  }

  // DeleteRange [key03, key07)
  s = db->DeleteRange(leveldb::WriteOptions(), "key03", "key07");
  assert(s.ok());

  // Force full compaction — tombstones should be physically removed
  db->CompactRange(nullptr, nullptr);
  std::cout << "Test 1 passed: compaction after DeleteRange completed" << std::endl;

  // Deleted keys should still be gone after compaction
  std::string value;
  for (int i = 3; i < 7; i++) {
    char key[10];
    snprintf(key, sizeof(key), "key%02d", i);
    s = db->Get(leveldb::ReadOptions(), key, &value);
    assert(s.IsNotFound());
  }
  std::cout << "Test 2 passed: deleted keys still gone after compaction" << std::endl;

  // Surviving keys should still exist
  std::vector<std::pair<std::string, std::string>> result;
  s = db->Scan(leveldb::ReadOptions(), "key00", "key99", &result);
  assert(s.ok());
  assert(result.size() == 6);
  std::cout << "Test 3 passed: scan after compaction shows 6 keys" << std::endl;

  // Re-insert a deleted key, compact again, verify it persists
  db->Put(leveldb::WriteOptions(), "key05", "revived");
  db->CompactRange(nullptr, nullptr);
  s = db->Get(leveldb::ReadOptions(), "key05", &value);
  assert(s.ok() && value == "revived");
  std::cout << "Test 4 passed: re-inserted key survives compaction" << std::endl;

  std::cout << "\nAll Compaction interaction tests passed!" << std::endl;
  delete db;
  return 0;
}
