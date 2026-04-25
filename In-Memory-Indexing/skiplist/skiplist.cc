#include "skiplist.h"

#include <algorithm>
#include <limits>
#include <random>

// SkipList Constructor. head node, level에 따른 초기 설정 필요
SkipList::SkipList(int max_level, float p)
    : head_(nullptr), max_level_(std::max(1, max_level)), p_(p), next_seq_(1) {
  // code
  
  // 최상위 레벨의 시작점 역할을 할 Dummy Head 노드 할당
  head_ = new Node{0, 0, "", false, nullptr, nullptr};
  Node* curr = head_;

 // max_level_ 깊이만큼 수직으로 내려가며 각 층의 Head 노드들을 생성하고 down 포인터로 연결
  for (int i = 1; i < max_level_; ++i) {
    curr->down = new Node{0, 0, "", false, nullptr, nullptr};
    curr = curr->down;
  }
  
}

// SkipList Destructor. 생성한 노드에 대해 모두 delete
SkipList::~SkipList() {
  // code
 // 최상위 레벨부터 최하위 레벨까지 층별로 내려가며 반복
  Node* curr_level = head_;
  while (curr_level != nullptr) {
    Node* next_level = curr_level->down; // 아래층 주소 미리 저장
    Node* curr = curr_level;
    // 현재 층에 존재하는 모든 가로 노드들을 순회하며 동적 할당 해제
    while (curr != nullptr) {
      Node* next = curr->next;  // 옆 노드 주소 미리 저장
      delete curr;
      curr = next;
    }
    curr_level = next_level;   // 다음 층으로 이동
  }
  
}

// SkipList Put operation시 높이 설정 함수
int SkipList::RandomLevel() {

  // code
  // 난수 발생기의 초기화 비용을 줄이기 위해 static으로 선언하여 재사용
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
  int level = 1;
  // 확률 p_ 미만이 나올 때마다 층수를 올리며 max_level_을 넘지 않도록 함
  while (dist(gen) < p_ && level < max_level_) level++;
  return level;
  

  return 0;
}

// SkipList에 새로운 key 및 value를 삽입하는 Put 함수
// sequence number 필요
void SkipList::Put(int key, const std::string& value) {
  // code

  int64_t seq = next_seq_++;   // 삽입 시마다 증가하는 고유 시퀀스 번호
  // RandomLevel() 동일하게 새로 삽입할 노드의 타겟 층수를 계산
  int level = 1;
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
  while (dist(gen) < p_ && level < max_level_) level++;

  // 삽입 위치의 왼쪽 노드들을 저장할 포인터 배열
  std::vector<Node*> update(max_level_, nullptr);
  Node* curr = head_;

  // 최상위 층부터 탐색하여 각 층에서 key가 들어갈 직전 위치를 찾음
  for (int i = max_level_ - 1; i >= 0; --i) {
    // 키가 작거나, 키가 같아도 시퀀스 번호가 더 크면 오른쪽으로 이동
    while (curr->next && (curr->next->key < key || (curr->next->key == key && curr->next->seq > seq))) {
      curr = curr->next;
    }
    update[i] = curr;        // 현재 층(i)에서 삽입이 일어날 위치 직전 노드를 기록
    if (i > 0) curr = curr->down;   // 우측 이동이 끝나면 아래층으로 하강
  }

  // 결정된 level만큼 노드를 생성하고 update 배열을 이용해 물리적으로 연결
  Node* prev_down = nullptr;
  for (int i = 0; i < level; ++i) {
    // 기존 update[i]의 next를 새 노드의 next로 연결하여 Linked List 중간에 끼워 넣음
    Node* new_node = new Node{key, seq, value, false, update[i]->next, nullptr};
    update[i]->next = new_node;

    // 수직 방향 down을 연결하여 스킵리스트 구조 형성
    if (prev_down) new_node->down = prev_down;
    prev_down = new_node;
  }
  
}

// SkipList에 서 key에 해당하는 value 찾기. 존재하면 true, 없으면 (tombstone
// 고려) false 반환. value는 out_value에 저장
bool SkipList::Get(int key, std::string* out_value) const {

  // code
  Node* curr = head_;
  // 상위 레벨을 이용해 빠르게 목표 키 근처로 이동
  for (int i = max_level_ - 1; i >= 0; --i) {
    // 찾고자 하는 키보다 작거나, 키가 같더라도 시퀀스가 Max보다 큰 경우 우측 이동
    while (curr->next && (curr->next->key < key || (curr->next->key == key && curr->next->seq > std::numeric_limits<int64_t>::max()))) {
      curr = curr->next;
    }
    if (i > 0) curr = curr->down;
  }

  // 최하단(레벨 0)까지 내려온 후, 우측 노드가 목표 노드 후보
  Node* node = curr->next;

  // 찾은 노드의 키가 일치하는지 확인
  if (node && node->key == key) {
    // 삭제 마커가 찍힌 노드라면 특수 문자열을 반환하고 찾은 것으로 간주
    if (node->tombstone) {
      if (out_value) *out_value = "\0TOMBSTONE\0"; // 삭제되었다는 신호 전송
      return true; // 찾긴 찾았어라는 뜻
    }
    // 삭제되지 않은 유효한 데이터라면 값을 복사하여 전달
    if (out_value) *out_value = node->value;
    return true;
  }
  return false; // 리스트 끝까지 탐색했으나 해당 키가 존재하지 X
  

}

// SkipList Delete operation. Tombstone으로 삭제 진행
bool SkipList::Delete(int key) {

  // code
// 실제 값을 비우고 새로운 삭제 버전 노드를 추가
  int64_t seq = next_seq_++;
  int level = 1;
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
  while (dist(gen) < p_ && level < max_level_) level++;

  std::vector<Node*> update(max_level_, nullptr);
  Node* curr = head_;
  for (int i = max_level_ - 1; i >= 0; --i) {
    while (curr->next && (curr->next->key < key || (curr->next->key == key && curr->next->seq > seq))) {
      curr = curr->next;
    }
    update[i] = curr;
    if (i > 0) curr = curr->down;
  }

  // tombstone 필드를 true로 설정한 노드를 삽입하여 이후 검색 시 삭제됨을 알림
  Node* prev_down = nullptr;
  for (int i = 0; i < level; ++i) {
    Node* new_node = new Node{key, seq, "", true, update[i]->next, nullptr};
    update[i]->next = new_node;
    if (prev_down) new_node->down = prev_down;
    prev_down = new_node;
  }
  return true;
  

}

// SkipList range scan operation. 해당하는 노드를 vector에 모아 반환
std::vector<std::pair<int, std::string>>
SkipList::RangeScan(int start_key, int end_key) const {
  std::vector<std::pair<int, std::string>> out;

  // code
// 최하단 레벨로 이동
  Node* curr = head_;
  while (curr->down) curr = curr->down;  // 최하단으로 곧장 
  curr = curr->next;       // 첫 번째 실제 데이터 노드 진입

  int last_key = -1;
  bool first = true;

  // 정렬된 리스트를 따라가며 범위 내의 데이터를 벡터에 담음
  while (curr && curr->key <= end_key) {
    // 중복된 키가 있을 경우 최신 시퀀스를 가진 첫 번째 노드만 선택
    if (curr->key >= start_key && (first || curr->key != last_key)) {

      // Tombstone이라도 일단 넣는다. 그래야 MemDB에서 과거 데이터를 덮어쓴다.
      if (curr->tombstone) out.push_back({curr->key, "\0TOMBSTONE\0"});
      else out.push_back({curr->key, curr->value});
      
      last_key = curr->key;    // 중복 확인을 위해 현재 처리한 키를 기록
      first = false;
    }
    curr = curr->next;   // 우측으로 한 칸 이동하여 스캔 계속
  }


  return out;
}
