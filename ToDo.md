# COP290 Assignment 3 — Range Scan & Range Delete Implementation

## Key Concepts

### How LevelDB's Iterator Works
- `DBImpl::NewIterator()` in `db/db_impl.cc:1168`
- Creates a user-facing iterator merging MemTable + Immutable MemTable + all SSTable files
- Automatically hides deleted keys (tombstones) and shows only the latest version
- Methods: `Seek(target)`, `Next()`, `Valid()`, `key()`, `value()`, `status()`

### How LevelDB's Delete Works
- `DB::Delete()` in `db/db_impl.cc:1495`
- Does NOT physically remove data — writes a tombstone marker (`kTypeDeletion`) into MemTable
- Tombstone physically removed later during compaction (`DoCompactionWork`, line ~927)

### How WriteBatch Works
- `include/leveldb/write_batch.h` and `db/write_batch.cc`
- Groups multiple Put/Delete operations into one atomic write
- `batch.Delete(key)` adds a tombstone; `db->Write(options, &batch)` applies it

### How Key Comparison Works
- In `DBImpl`, use `user_comparator()->Compare(a, b)` — returns <0, 0, or >0
- Default is bytewise (lexicographic) comparison

### Classes That Inherit from DB
- `DBImpl` in `db/db_impl.h` — the real implementation
- `ModelDB` in `db/db_test.cc:2108` — test-only mock (must also get new methods)

---

## Steps

### Phase 1: Implement Range Scan

- [x] **Step 1**: Understand the Scan API signature from the assignment PDF
  ```cpp
  Status DB::Scan(const ReadOptions&,
                  const Slice& start_key,
                  const Slice& end_key,
                  std::vector<std::pair<std::string, std::string>>* result)
  ```
  Returns all key-value pairs in half-open interval `[start_key, end_key)`.
  Uses iterator interface. Returns latest visible version of each key.
  Empty result if no keys in range.

- [x] **Step 2**: Declare Scan in the base DB class (`include/leveldb/db.h`)
  - Add includes at top (after `#include <cstdio>`): `<string>`, `<utility>`, `<vector>`
  - Add pure virtual Scan declaration after the `Get` method (line 88)

- [x] **Step 3**: Declare Scan override in DBImpl (`db/db_impl.h`)
  - Add includes (after `#include <string>`): `<utility>`, `<vector>`
  - Add Scan override declaration after `Get` (line 44)

- [x] **Step 4**: Write the Scan implementation (`db/db_impl.cc`)
  - Add before `DBImpl::NewIterator` (line 1168)
  - Create iterator via `NewIterator(options)`
  - `Seek(start_key)`, loop while `Valid()` and `key < end_key`, collect pairs
  - Check `iter->status()`, delete iterator, return status

- [x] **Step 5**: Add Scan to ModelDB (`db/db_test.cc`)
  - After `Get` method (~line 2127)
  - Same logic but use `Slice::compare()` instead of `user_comparator()`

- [x] **Step 7**: Add DeleteRange declaration to `include/leveldb/db.h`
  - Pure virtual, right after Scan declaration
  ```cpp
  virtual Status DeleteRange(const WriteOptions& options,
                             const Slice& start_key,
                             const Slice& end_key) = 0;
  ```

- [x] **Step 8**: Add DeleteRange declaration to `db/db_impl.h`
  - Override, right after Scan override

- [x] **Step 9**: Add temporary DeleteRange stub in `db/db_impl.cc`
  - Just `return Status::OK();` so the project compiles while testing Scan

- [x] **Step 10**: Add temporary DeleteRange stub to ModelDB (`db/db_test.cc`)
  - Just `return Status::OK();`

- [x] **Step 11**: Build and verify everything compiles
  ```bash
  mkdir -p build && cd build
  cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_STANDARD=17 ..
  cmake --build . -j$(nproc)
  ```

- [x] **Step 12**: Write a quick test for Scan (`test_scan.cc`)
  - Insert key00..key09
  - Test: `Scan("key03", "key07")` → {key03, key04, key05, key06}
  - Test: empty range (start == end)
  - Test: range with no keys
  - Test: full scan
  - Test: scan returns latest value after overwrite

- [x] **Step 13**: Compile and run the Scan test
  ```bash
  g++ -std=c++17 -I../include -L. -o test_scan ../test_scan.cc -lleveldb -lpthread
  ./test_scan
  ```

---

### Phase 2: Implement Range Delete

- [x] **Step 14**: Understand the DeleteRange approach
  - Scan to find all existing keys in the range
  - Create a WriteBatch with a Delete for each key
  - Write the batch (writes tombstones atomically)

- [x] **Step 15-16**: Replace DeleteRange stub with real implementation (`db/db_impl.cc`)
  - Scan for keys using iterator
  - If empty, return OK
  - Create WriteBatch, add Delete for each key, call `Write(options, &batch)`

- [x] **Step 17**: Replace ModelDB DeleteRange stub with real implementation (`db/db_test.cc`)
  - Same logic using `Slice::compare()`

- [x] **Step 18**: Rebuild
  ```bash
  cd build && cmake --build . -j$(nproc)
  ```

- [x] **Step 19**: Write a test for DeleteRange (`test_delete_range.cc`)
  - Insert key00..key09
  - DeleteRange [key03, key07)
  - Verify deleted keys return NotFound
  - Verify keys outside range still exist
  - Scan after delete shows 6 keys
  - Re-insert deleted key works
  - Delete empty range returns OK

- [x] **Step 20**: Compile and run the DeleteRange test

---

### Phase 3: Final Verification

- [x] **Step 21**: Run existing LevelDB tests
  ```bash
  cd build && ctest --output-on-failure
  ```

- [x] **Step 22**: Test DeleteRange + Compaction interaction
  - Insert data, DeleteRange, force compaction via `CompactRange(nullptr, nullptr)`
  - Verify deleted keys are still gone after compaction

- [x] **Step 23**: Clean up test files and build artifacts

---

## Files Modified

| File | Changes |
|------|---------|
| `include/leveldb/db.h` | Add includes; add `Scan` and `DeleteRange` pure virtual methods |
| `db/db_impl.h` | Add includes; add `Scan` and `DeleteRange` override declarations |
| `db/db_impl.cc` | Add `Scan` and `DeleteRange` implementations (before `NewIterator`) |
| `db/db_test.cc` | Add `Scan` and `DeleteRange` to `ModelDB` class |
