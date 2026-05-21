#include "sstable.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>

namespace {
struct SSTableHeader {
  bool has_metadata = false;
  int smallest_key = 0;
  int largest_key = 0;
  int64_t oldest_seq = 0;
  int64_t newest_seq = 0;
  bool has_bloom_filter = false;
  BloomFilter bloom_filter;
};

BloomFilter BuildBloomFilter(const std::vector<SSTableEntry>& entries,
                             size_t bits_per_key, size_t hash_count) {
  std::vector<int> keys;
  keys.reserve(entries.size());
  for (const auto& entry : entries) {
    keys.push_back(entry.key);
  }
  return BuildBloomFilterFromKeys(keys, bits_per_key, hash_count);
}

bool ReadSSTableHeader(std::ifstream* in, SSTableHeader* header) {
  
  // SSTable header를 읽는 함수.
  // Bloom filter bonus 진행시 bloom bits를 읽는 작업도 진행
  //구현
  std::string line;
  if (!std::getline(*in, line)) return false;

  std::istringstream iss(line);
  std::string op;
  int has_bloom;

  //첫줄에서 meta 태그를 확인하고, 블룸 필터 유무 , 키/시퀀스 범위 파싱
  if (!(iss >> op) || op != "META") return false;
  if (!(iss >> has_bloom >> header->smallest_key >> header->largest_key >>
        header->oldest_seq >> header->newest_seq)) {
    return false;
  }

  header->has_bloom_filter = (has_bloom == 1);
  header->has_metadata = true;

  // 블룸필터가 활성화된 경우, 다음 줄(bloom)을 읽어와 비트 배열을 디코딩
  if (header->has_bloom_filter) {
    if (!std::getline(*in, line)) return false;
    std::istringstream biss(line);
    std::string bop, encoded_bits;
    if (!(biss >> bop) || bop != "BLOOM") return false;
    if (!(biss >> header->bloom_filter.bit_count >>
          header->bloom_filter.hash_count >> encoded_bits)) {
      return false;
    }
    // hex 문자열로 저장된 블룸 필터를 실제 byte 배열로 복원
    if (!DecodeBloomFilterBits(encoded_bits, &header->bloom_filter.bits)) {
      return false;
    }
  }
  //구현

  return true;
}

bool ParseSSTableDataLine(const std::string& line, SSTableEntry* entry) {
  std::istringstream iss(line);
  std::string op;
  if (!(iss >> op)) {
    return false;
  }

  if (op == "P") {
    // Put operation
    //구현
    // key와 sequence number 를 스트림에서 추출
    if (!(iss >> entry->key >> entry->seq)) return false;
    //남은 선행 공백을 제거하고, 라인 끝까지의 문자열을 value 로 저장
    std::getline(iss >> std::ws, entry->value);
    // 일반 삽입 연산이므로 tombstone 을 false로 설정
    entry->tombstone = false;
    return true;
    //구현
  }

  if (op == "D") {
    // Delete operation
    //구현
    //Key와 Sequence Number를 추출 
    if (!(iss >> entry->key >> entry->seq)) return false;
    entry->value = "";
    //삭제 연산임을 나타내기 위해 Tombstone을 true로 설정
    entry->tombstone = true;
    return true;
  }
    //구현
  

  return false;
}

std::optional<uint64_t> ParseSSTFileId(const std::string& name) {
  // SSTable 이름 parsing
  const std::string prefix = "sst_";
  const std::string suffix = ".txt";
  if (name.size() <= prefix.size() + suffix.size()) {
    return std::nullopt;
  }
  if (name.rfind(prefix, 0) != 0) {
    return std::nullopt;
  }
  if (name.substr(name.size() - suffix.size()) != suffix) {
    return std::nullopt;
  }
  const std::string number = name.substr(
      prefix.size(), name.size() - prefix.size() - suffix.size());
  if (number.empty()) {
    return std::nullopt;
  }
  for (char c : number) {
    if (c < '0' || c > '9') {
      return std::nullopt;
    }
  }
  return static_cast<uint64_t>(std::stoull(number));
}

SSTableHeader BuildHeaderFromEntries(const std::vector<SSTableEntry>& entries,
                                     bool has_bloom_filter,
                                     BloomFilter bloom_filter) {
  // entry를 기반으로 SSTable header를 작성하는 함수. 필요시 사용
  SSTableHeader header;
  header.has_bloom_filter = has_bloom_filter;
  header.bloom_filter = std::move(bloom_filter);
  if (entries.empty()) {
    throw std::invalid_argument("cannot write empty SSTable");
  }

  header.has_metadata = true;
  header.smallest_key = entries.front().key;
  header.largest_key = entries.front().key;
  header.oldest_seq = entries.front().seq;
  header.newest_seq = entries.front().seq;
  for (const auto& entry : entries) {
    header.smallest_key = std::min(header.smallest_key, entry.key);
    header.largest_key = std::max(header.largest_key, entry.key);
    header.oldest_seq = std::min(header.oldest_seq, entry.seq);
    header.newest_seq = std::max(header.newest_seq, entry.seq);
  }
  return header;
}
}  // namespace

// *****

void EnsureSSTDir(const std::string& sst_dir) {
  std::filesystem::create_directories(sst_dir);
}

bool IsSSTDirEmpty(const std::string& sst_dir) {
  EnsureSSTDir(sst_dir);
  return std::filesystem::directory_iterator(sst_dir) ==
         std::filesystem::directory_iterator();
}

// ***** Directory open시 사용하는 함수.

std::vector<SSTableFile> ListSSTables(const std::string& sst_dir,
                                     bool load_bloom_filter) {
  EnsureSSTDir(sst_dir);
  std::vector<SSTableFile> out;

  // sst_dir의 SSTable을 읽고 SSTableFile struct vector에 등록하는 함수
  //구현
  //디렉토리 내의 모든 파일을 순회하며 "sst_*.txt" 형태의 파일인지 검사
  for (const auto& entry : std::filesystem::directory_iterator(sst_dir)) {
    if (entry.is_regular_file()) {
      auto id_opt = ParseSSTFileId(entry.path().filename().string());
      if (id_opt) {
        SSTableFile file;
        file.id = *id_opt;
        file.path = entry.path().string();

        //유효한 SSTable 파일이면 헤더를 읽어 메타데이터 범위를 file 객체에 복사
        std::ifstream in(file.path);
        SSTableHeader header;
        if (ReadSSTableHeader(&in, &header)) {
          file.smallest_key = header.smallest_key;
          file.largest_key = header.largest_key;
          file.oldest_seq = header.oldest_seq;
          file.newest_seq = header.newest_seq;
          file.has_bloom_filter = header.has_bloom_filter;

          //블룸 필터 로드 옵션이 켜져 있으면 메모리에 함께 적재
          if (load_bloom_filter && header.has_bloom_filter) {
            file.bloom_filter = std::move(header.bloom_filter);
          }
          out.push_back(std::move(file));
        }
      }
    }
  }

  //File ID를 기준으로 오름차순 정렬하여 오래된 파일부터 최신 파일 순으로 정렬을 보장
  std::sort(out.begin(), out.end(), [](const SSTableFile& a, const SSTableFile& b) {
    return a.id < b.id;
  });
  //구현

  return out;
}

SSTableFile WriteSSTable(const std::string& sst_dir, uint64_t file_id,
                         const std::vector<SSTableEntry>& entries,
                         bool write_bloom_filter, size_t bloom_bits_per_key,
                         size_t bloom_hash_count) {
  SSTableFile file;

  // 주어진 entries에서 SSTable을 작성하는 함수
  //구현
  //파일 ID를 기반으로 생성될 텍스트 파일의 경로를 지정
  file.id = file_id;
  file.path = sst_dir + "/sst_" + std::to_string(file_id) + ".txt";

  //블룸 필터 옵션이 활성화된 경우, 주어진 entry의 키들을 바탕으로 필터를 생성
  BloomFilter bloom;
  if (write_bloom_filter) {
    bloom = BuildBloomFilter(entries, bloom_bits_per_key, bloom_hash_count);
  }

  //Entry들을 순회하여 최소/최대 키 등을 파악해 메타데이터 헤더를 구성
  SSTableHeader header = BuildHeaderFromEntries(entries, write_bloom_filter, bloom);

  std::ofstream out(file.path);
  //파일의 첫 줄에 META 정보를 작성
  out << "META " << (header.has_bloom_filter ? "1" : "0") << " "
      << header.smallest_key << " " << header.largest_key << " "
      << header.oldest_seq << " " << header.newest_seq << "\n";

  //블룸 필터가 존재하면 두 번째 줄에 BLOOM 정보와 16진수로 인코딩된 비트열을 작성
  if (header.has_bloom_filter) {
    out << "BLOOM " << header.bloom_filter.bit_count << " "
        << header.bloom_filter.hash_count << " "
        << EncodeBloomFilterBits(header.bloom_filter.bits) << "\n";
  }

  //실제 데이터(Key-Value 쌍)를 포맷에 맞게 파일에 쓴다 (Tombstone 여부에 따라 D 또는 P 사용)
  for (const auto& entry : entries) {
    if (entry.tombstone) {
      out << "D " << entry.key << " " << entry.seq << "\n";
    } else {
      out << "P " << entry.key << " " << entry.seq << " " << entry.value << "\n";
    }
  }

  //작성 완료된 파일의 메타정보를 file 구조체에 담아 반환
  file.smallest_key = header.smallest_key;
  file.largest_key = header.largest_key;
  file.oldest_seq = header.oldest_seq;
  file.newest_seq = header.newest_seq;
  file.has_bloom_filter = header.has_bloom_filter;
  file.bloom_filter = std::move(header.bloom_filter);
  //구현

  return file;
}

bool GetFromSSTable(const SSTableFile& file, int key, std::string* value,
                    bool* tombstone) {

  // SSTable에서 key를 읽는 함수
  // Bloom filter 존재시 먼저 읽고 탐색을 진행해야 함
  //구현
  //메타데이터의 최소/최대 키 범위를 확인하여, 찾고자 하는 키가 없으면 즉시 종료
  if (key < file.smallest_key || key > file.largest_key) {
    return false;
  }

  // Bloom filter 보너스 적용시 먼저 탐색
  if (file.has_bloom_filter && !file.bloom_filter.MayContain(key)) {
    return false;
  }

  std::ifstream in(file.path);
  SSTableHeader header;
  if (!ReadSSTableHeader(&in, &header)) return false;

  std::string line;
  // 파일의 데이터를 한 줄씩 읽어가며 파싱
  while (std::getline(in, line)) {
    SSTableEntry entry;
    if (ParseSSTableDataLine(line, &entry)) {
      if (entry.key == key) {
        *value = entry.value;
        *tombstone = entry.tombstone;
        return true;
      }
      // SSTable 내부도 정렬되어 있으므로 해당 키를 넘어서면 더 탐색할 필요 없음
      if (entry.key > key) break;
    }
  }
  //구현

  return false;
}

std::vector<SSTableEntry> RangeScanSSTable(const SSTableFile& file,
                                           int start_key, int end_key) {
  
  // SSTable에서 Range scan을 진행하는 함수
  //구현
  std::vector<SSTableEntry> result;

  // 파일 범위가 찾고자 하는 범위와 아예 겹치지 않으면 빈 결과 즉시 리턴
  if (start_key > file.largest_key || end_key < file.smallest_key) {
    return result;
  }

  std::ifstream in(file.path);
  SSTableHeader header;
  // 헤더를 정상적으로 읽지 못하면 빈 결과 리턴
  if (!ReadSSTableHeader(&in, &header)) {
    return result;
  }

  std::string line;
  while (std::getline(in, line)) {
    SSTableEntry entry;
    if (ParseSSTableDataLine(line, &entry)) {
      // 키가 범위 안에 있다면 결과에 추가
      if (entry.key >= start_key && entry.key <= end_key) {
        result.push_back(entry);
      }
      // SSTable은 정렬되어 있으므로, 찾고자 하는 최대 키를 넘어서면 탐색 중지
      if (entry.key > end_key) {
        break;
      }
    }
  }

  return result;
  //구현

  std::vector<SSTableEntry> out;

  return out;
}
