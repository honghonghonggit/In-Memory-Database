#include "compaction.h"

#include <algorithm>
#include <filesystem>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>

namespace {
void RemoveSSTableFile(const SSTableFile& file) {
  // Compaction 완료 후 SSTable 삭제
  //구현
  //디스크에서 병합이 끝난 기존 SSTable 파일을 물리적으로 삭제
  std::filesystem::remove(file.path);
  //구현
}
} // namespace

std::optional<SSTableFile>
CompactAllSSTables(const std::string& sst_dir,
                   const std::vector<SSTableFile>& files,
                   uint64_t output_file_id, bool write_bloom_filter,
                   size_t bloom_bits_per_key, size_t bloom_hash_count) {

  // 모든 SSTable Compaction 진행
  //구현
  if (files.empty()) {
    return std::nullopt;
  }

  // 동일한 키에 대한 데이터 충돌 시, 가장 높은 시퀀스(최신) 데이터만 추려내기 위해 map을 활용
  std::map<int, SSTableEntry> latest_entries;

  //병합 대상인 모든 SSTable을 순회하며 데이터를 모두 메모리로 스캔
  for (const auto& file : files) {
    auto entries = RangeScanSSTable(file, std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
    for (const auto& entry : entries) {
      auto it = latest_entries.find(entry.key);
      // 이전에 기록된 시퀀스보다 더 높은(최신) 시퀀스를 가진 데이터가 나타나면 덮어씀
      if (it == latest_entries.end() || it->second.seq < entry.seq) {
        latest_entries[entry.key] = entry;
      }
    }
  }

  //가장 최신 데이터들 중에서 Tombstone으로 마킹된 데이터들은
  //새로운 테이블에 불필요하므로 완전히 폐기하고 유효한 데이터만 필터링
  std::vector<SSTableEntry> compacted_entries;
  for (const auto& [key, entry] : latest_entries) {
    if (!entry.tombstone) {
      compacted_entries.push_back(entry);
    }
  }

  //압축 과정이 끝났으므로, 병합 대상이었던 기존 SSTable 파일들을 디스크에서 삭제
  for (const auto& file : files) {
    RemoveSSTableFile(file);
  }

  //최종적으로 살아남은 유효 데이터가 존재한다면 새 SSTable 파일로 합쳐서 디스크에 작성
  if (!compacted_entries.empty()) {
    return WriteSSTable(sst_dir, output_file_id, compacted_entries,
                        write_bloom_filter, bloom_bits_per_key, bloom_hash_count);
  }

  return std::nullopt;
  //구현

  std::optional<SSTableFile> compacted_file;
  return compacted_file;
}
