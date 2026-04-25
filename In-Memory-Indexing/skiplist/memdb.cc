#include "memdb.h"

#include <map>
#include <unordered_set>
#include <utility>

// SkipList를 사용하여 Out-of-place update를 진행하는 InMemoryDB
// Memtable 크기를 지정하여 가득 찼을 시 Immutable Memtable로 변경

InMemoryDB::MemTable::MemTable(const MemDBOptions& options)
    : list(options.skiplist_max_height, options.skiplist_p), size_bytes(0),
      immutable(false) {}

InMemoryDB::InMemoryDB(const MemDBOptions& options)
    : options_(options), mutable_(std::make_unique<MemTable>(options_)) {}

// Put operation 구현
// sequence number 구현 필요
void InMemoryDB::Put(int key, const std::string& value) {
  // code
// 삽입될 데이터의 크기(바이트)를 계산
  size_t bytes = EntryBytes(key, value);
  // 현재 Mutable MemTable에 공간이 충분한지 확인, 부족하면 Immutable로 전환 , 새 MemTable 생성
  EnsureMutableCapacity(bytes);
  // 스킵리스트에 데이터를 삽입하고, MemTable의 현재 사용량을 갱신
  mutable_->list.Put(key, value);
  mutable_->size_bytes += bytes;

}

// Get operation 구현
bool InMemoryDB::Get(int key, std::string* out_value) const {

  // code

  std::string temp_val;
  // 1. 최신 데이터가 있는 Mutable MemTable을 우선 탐색
  if (mutable_->list.Get(key, &temp_val)) {
    if (temp_val == "\0TOMBSTONE\0") return false; // 삭제 확인되면 중단
    if (out_value) *out_value = temp_val;
    return true;
  }
  // 2. Immutable들 최신순으로 확인
  for (auto it = immutables_.rbegin(); it != immutables_.rend(); ++it) {
    if ((*it)->list.Get(key, &temp_val)) {
      if (temp_val == "\0TOMBSTONE\0") return false; // 삭제 확인되면 중단
      if (out_value) *out_value = temp_val;
      return true;
    }
  }
  return false; // 모든 MemTable을 뒤져도 없으면 존재하지 않는 키


}

// Delete operation 구현. Tombstone 사용
void InMemoryDB::Delete(int key) {
  // code
// tombstone 삽입도 일종의 쓰기 연산이므로 용량을 계산함 
  size_t bytes = EntryBytes(key, "");
  EnsureMutableCapacity(bytes);
  // 스킵리스트에 tombston 삽입 및 사용량 갱신
  mutable_->list.Delete(key);
  mutable_->size_bytes += bytes;

}

// RangeScan operation 구현
std::vector<std::pair<int, std::string>>
InMemoryDB::RangeScan(int start_key, int end_key) const {
  std::vector<std::pair<int, std::string>> out;

  // code
 // 동일한 키에 대한 다중 버전을 병합하기 위해 map 사용
  std::map<int, std::string> merged;
  // 과거(Immutable)부터 순차적으로 넣어서 최신 데이터가 덮어쓰게 함
  for (const auto& imm : immutables_) {
    for (auto& p : imm->list.RangeScan(start_key, end_key)) {
      merged[p.first] = p.second;
    }
  }
  // 가장 최신(Mutable) 데이터로 최종 덮어쓰기
  for (auto& p : mutable_->list.RangeScan(start_key, end_key)) {
    merged[p.first] = p.second;
  }

  // 최종 결과에서 Tombstone인 녀석들만 걸러내기
  for (auto& p : merged) {
    if (p.second != "\0TOMBSTONE\0") {
      out.push_back(p);
    }
  }


  return out;
}

// Memtable size 제한 확인하는 함수
void InMemoryDB::EnsureMutableCapacity(size_t entry_bytes) {
  // code
 // 현재 삽입할 데이터 크기를 더했을 때 최대 허용치를 초과하는지 검사
  if (mutable_->size_bytes + entry_bytes > options_.max_memtable_bytes) {
    // 초과한다면 현재 MemTable의 상태를 immutable = true로 잠그고 리스트로 이동
    mutable_->immutable = true;
    immutables_.push_back(std::move(mutable_));
    mutable_ = std::make_unique<MemTable>(options_); // 새로운 쓰기 요청을 받을 빈 Mutable MemTable을 새로 할당함
  }

}

// 필요시 사용
size_t InMemoryDB::ImmutableCount() const { return immutables_.size(); }

size_t InMemoryDB::MutableSizeBytes() const { return mutable_->size_bytes; }

size_t InMemoryDB::EntryBytes(int key, const std::string& value) const {
  return sizeof(key) + value.size();
}
