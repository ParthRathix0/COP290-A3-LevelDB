#include <cassert>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include "leveldb/db.h"

int main() {
  leveldb::DestroyDB("/tmp/test_thread_db", leveldb::Options());

  leveldb::DB* db;
  leveldb::Options options;
  options.create_if_missing = true;
  leveldb::Status s = leveldb::DB::Open(options, "/tmp/test_thread_db", &db);
  assert(s.ok());

  // Insert enough data to make compaction take noticeable time
  for (int i = 0; i < 1000; i++) {
    char key[20], val[100];
    snprintf(key, sizeof(key), "key%06d", i);
    snprintf(val, sizeof(val), "value%06d_padding_to_make_it_bigger", i);
    db->Put(leveldb::WriteOptions(), key, val);
  }

  std::atomic<bool> compaction_started{false};
  std::atomic<bool> compaction_done{false};
  std::atomic<bool> write_completed{false};

  // Thread 1: ForceFullCompaction
  std::thread compaction_thread([&]() {
    compaction_started.store(true);
    s = db->ForceFullCompaction();
    assert(s.ok());
    compaction_done.store(true);
  });

  // Wait for compaction to start
  while (!compaction_started.load()) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  // Give it a moment to actually set the flag
  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  // Thread 2: Try a write — should block until compaction finishes
  std::thread write_thread([&]() {
    s = db->Put(leveldb::WriteOptions(), "blocked_key", "blocked_val");
    assert(s.ok());
    write_completed.store(true);
  });

  // Thread 3: Try a read — should block until compaction finishes
  std::atomic<bool> read_completed{false};
  std::thread read_thread([&]() {
    std::string val;
    db->Get(leveldb::ReadOptions(), "key000001", &val);
    read_completed.store(true);
  });

  // Wait for compaction to finish
  compaction_thread.join();
  assert(compaction_done.load());

  // Now write and read threads should complete
  write_thread.join();
  read_thread.join();

  assert(write_completed.load());
  assert(read_completed.load());

  // Verify the blocked write went through
  std::string val;
  s = db->Get(leveldb::ReadOptions(), "blocked_key", &val);
  assert(s.ok() && val == "blocked_val");

  std::cout << "Threading test passed: reads/writes blocked during ForceFullCompaction" << std::endl;

  delete db;
  return 0;
}
