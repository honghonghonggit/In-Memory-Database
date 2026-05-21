#include "bloom_filter.h"

#include <algorithm>
#include <cstdint>

namespace { // Bloom filter 제작에 필요한 함수들
size_t PositiveModulo(uint64_t value, size_t mod) { 
  return static_cast<size_t>(value % static_cast<uint64_t>(mod));
}

uint64_t MixKey(int key, uint64_t seed) {
  uint64_t x = static_cast<uint32_t>(key);
  x ^= seed + 0x9e3779b97f4a7c15ULL + (x << 6) + (x >> 2);
  x ^= x >> 30;
  x *= 0xbf58476d1ce4e5b9ULL;
  x ^= x >> 27;
  x *= 0x94d049bb133111ebULL;
  x ^= x >> 31;
  return x;
}

uint64_t SimpleHash(int key, size_t hash_function_index) {
  const uint64_t seed =
      0x9e3779b97f4a7c15ULL * static_cast<uint64_t>(hash_function_index + 1);
  return MixKey(key, seed);
}

void SetBit(std::vector<uint8_t>* bits, size_t index) {
  (*bits)[index / 8] |= static_cast<uint8_t>(1u << (index % 8));
}

bool GetBit(const std::vector<uint8_t>& bits, size_t index) {
  return (bits[index / 8] & static_cast<uint8_t>(1u << (index % 8))) != 0;
}

char NibbleToHex(uint8_t value) {
  return static_cast<char>(value < 10 ? ('0' + value) : ('a' + value - 10));
}

bool HexToNibble(char c, uint8_t* value) {
  if (c >= '0' && c <= '9') {
    *value = static_cast<uint8_t>(c - '0');
    return true;
  }
  if (c >= 'a' && c <= 'f') {
    *value = static_cast<uint8_t>(10 + c - 'a');
    return true;
  }
  if (c >= 'A' && c <= 'F') {
    *value = static_cast<uint8_t>(10 + c - 'A');
    return true;
  }
  return false;
}
}  // namespace

size_t BloomByteSize(size_t bit_count) { return (bit_count + 7) / 8; }

std::string EncodeBloomFilterBits(const std::vector<uint8_t>& bytes) {
  std::string out;
  // bloom filter bytes를 string으로 encoding하는 함수
  //구현
  // 바이트 배열을 16진수(Hex) 문자열로 변환, 1바이트당 2개의 문자가 필요하므로 용량을 2배로 예약
  out.reserve(bytes.size() * 2);
  for (uint8_t b : bytes) {
    //8비트 중 상위 4비트(High Nibble)와 하위 4비트(Low Nibble)를 각각 나누어 16진수 문자로 매핑
    out.push_back(NibbleToHex(b >> 4));
    out.push_back(NibbleToHex(b & 0x0F));
  }
  //구현

  return out;
}

bool DecodeBloomFilterBits(const std::string& encoded,
                           std::vector<uint8_t>* out) {
  if (encoded.size() % 2 != 0) {
    return false;
  }
  // SSTable에 문자열로 저장된 Bloom filter bit array를 hex에서 decoding하는 함수
  //구현
  out->clear();
  out->reserve(encoded.size() / 2); //두 개의 문자가 모여 1바이트가 되므로 절반 크기를 할당

  // 16진수 문자 2개씩 쌍으로 묶어 순회하며 원래의 1바이트 값으로 복원
  for (size_t i = 0; i < encoded.size(); i += 2) {
    uint8_t high, low;
    if (!HexToNibble(encoded[i], &high) || !HexToNibble(encoded[i + 1], &low)) {
      return false; // 유효하지 않은 Hex 문자가 들어있다면 복원에 실패
    }
    // 복원된 상위 4비트와 하위 4비트를 비트 OR 연산으로 합쳐 1바이트로 만듬
    out->push_back(static_cast<uint8_t>((high << 4) | low));
  }
  //구현

  return true;
}

BloomFilter BuildBloomFilterFromKeys(const std::vector<int>& keys,
                                     size_t bits_per_key,
                                     size_t hash_count) {
  BloomFilter filter;
  if (keys.empty() || bits_per_key == 0 || hash_count == 0) {
    return filter;
  }
  // key 목록으로부터 Bloom filter를 생성하는 함수
  //구현
  //요구되는 총 비트 수와 해시 함수 개수를 필터 구조체에 세팅
  filter.bit_count = keys.size() * bits_per_key;
  filter.hash_count = hash_count;
  //비트 개수를 8로 나누어 필요한 바이트 크기를 계산하고, 모든 비트를 0으로 초기화한 배열을 할당
  filter.bits.resize(BloomByteSize(filter.bit_count), 0);

  //모든 키에 대해 해시 함수를 돌려 블룸 필터 비트 배열에 기록
  for (int key : keys) {
    filter.Add(key);
  }
  //구현

  return filter;
}

void BloomFilter::Add(int key) {
  if (bit_count == 0 || hash_count == 0 || bits.empty()) {
    return;
  }
  // 하나의 key를 bloom filter에 등록하는 함수
  //구현
  // 지정된 해시 함수 개수(hash_count)만큼 반복하며, 서로 다른 시드(i)를 적용한 해시값들을 뽑아냄
  for (size_t i = 0; i < hash_count; ++i) {
    //해시 결과를 bit_count로 나눈 나머지를 구하여, 비트 배열의 어느 인덱스에 넣을지 결정
    size_t hash = PositiveModulo(SimpleHash(key, i), bit_count);
    SetBit(&bits, hash); // 해당 비트를 1로 킴
  }
  //구현

}

bool BloomFilter::MayContain(int key) const {
  if (bit_count == 0 || hash_count == 0 || bits.empty()) {
    return true;
  }
  // 주어진 key에 대해 해당 bloom filter로 검사하는 함수
  //구현
  // Add 함수와 동일한 방식으로 해시 함수들을 돌려가며 비트가 1로 켜져 있는지 확인
  for (size_t i = 0; i < hash_count; ++i) {
    size_t hash = PositiveModulo(SimpleHash(key, i), bit_count);
    // 검사 중 단 하나의 비트라도 0(켜져있지 않음)이라면, 해당 키는 '확실히 존재하지 않음'이므로 즉시 false를 반환
    if (!GetBit(bits, hash)) {
      return false;
    }
  }
  //구현

  return true;
}

bool BloomFilter::Empty() const { return bit_count == 0 || bits.empty(); }
