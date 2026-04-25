#include "bptree.h"

#include <algorithm>

// B+Tree Constructor. degree 설정 등 최초 설정 진행
BPlusTree::BPlusTree(int degree) : root_(nullptr), degree_(degree) {
  // code
  // 모든 멤버 변수는 멤버 초기화 리스트에서 초기화되었음.
  // 추가적인 설정이 필요 없다
}

// B+Tree Destructor. B+Tree에 존재하는 모든 Node delete 필요
BPlusTree::~BPlusTree() {
  // code
  
  if (!root_) return;
  // 재귀 호출로 인한 오버플로우를 방지하기 위해 트리를 순회하며 메모리를 해제
  std::vector<Node*> q = {root_};
  while (!q.empty()) {
    Node* curr = q.back(); q.pop_back();
    // 내부 노드인 경우 자식 포인터들을 큐에 추가하여 나중에 삭제하도록 예약
    if (!curr->is_leaf) for (Node* c : curr->children) q.push_back(c);
    delete curr; // 현재 노드 메모리 해제
  }
  
}

// B+Tree Put operation
void BPlusTree::Put(int key, const std::string& value) {
  // code
  
  // 1. 트리가 비어있는 경우: 새로운 리프 노드를 루트로 생성하고 첫 데이터 삽입
if (!root_) {
    root_ = new Node(true);
    root_->keys.push_back(key);
    root_->values.push_back(value);
    return;
  }
  // 2. 하향식 탐색 : 키가 삽입될 정확한 리프 노드를 찾음
  Node* curr = root_;
  while (!curr->is_leaf) {
    //  현재 키보다 큰 첫 번째 위치를 찾음 
    auto it = std::upper_bound(curr->keys.begin(), curr->keys.end(), key);
    curr = curr->children[std::distance(curr->keys.begin(), it)];
  }
  // 3. 리프 노드 내 삽입 위치 탐색 및 In-place 업데이트 처리
  auto it = std::lower_bound(curr->keys.begin(), curr->keys.end(), key);
  size_t idx = std::distance(curr->keys.begin(), it);
  // 이미 동일한 키가 존재한다면 (In-place update) 새로운 값으로 덮어쓰고 종료
  if (it != curr->keys.end() && *it == key) {
    curr->values[idx] = value;
    return;
  }
  // 새로운 키와 값을 정렬된 위치에 삽입
  curr->keys.insert(it, key);
  curr->values.insert(curr->values.begin() + idx, value);

  // 4. 상향식 노드 분할 : 노드의 키 개수가 허용치를 초과한 경우
  Node* node = curr;
  while (node->keys.size() >= (size_t)degree_) {
    int mid = node->keys.size() / 2;   // 분할할 중간 지점 계산
    Node* newNode = new Node(node->is_leaf);
    int upKey;    // 부모 노드로 승급될 키

    // 4-1. 리프 노드의 분할
    if (node->is_leaf) {
      // 절반의 데이터를 새로운 우측 형제 노드로 이동
      newNode->keys.assign(node->keys.begin() + mid, node->keys.end());
      newNode->values.assign(node->values.begin() + mid, node->values.end());
      node->keys.erase(node->keys.begin() + mid, node->keys.end());
      node->values.erase(node->values.begin() + mid, node->values.end());

      // Range Scan을 위한 리프 노드 간의 Linked List  재연결
      newNode->next = node->next; node->next = newNode;

      // 리프 노드의 분할에서는 복사된 우측 노드의 첫 번째 키가 부모로 올라감
      upKey = newNode->keys[0];
    } else { // 4-2. 내부 노드의 분할
      upKey = node->keys[mid];  // 내부 노드는 중간 키 자체가 부모로 완전히 올라감 

      // 승급하는 키의 우측 데이터 및 자식 포인터들을 새로운 노드로 이동
      newNode->keys.assign(node->keys.begin() + mid + 1, node->keys.end());
      newNode->children.assign(node->children.begin() + mid + 1, node->children.end());

      // 이동된 자식들의 부모 포인터를 새 노드로 업데이트
      for (Node* c : newNode->children) if (c) c->parent = newNode;

      node->keys.erase(node->keys.begin() + mid, node->keys.end());
      node->children.erase(node->children.begin() + mid + 1, node->children.end());
    }

    newNode->parent = node->parent;

    // 4-3. 루트 노드가 분할된 경우 트리의 높이가 증가함
    if (!node->parent) {
      Node* newRoot = new Node(false);  // 새로운 루트는 내부 노드
      newRoot->keys.push_back(upKey);
      newRoot->children.push_back(node);
      newRoot->children.push_back(newNode);
      node->parent = newNode->parent = newRoot;
      root_ = newRoot;
      break;  // 분할 종료
    } else {   // 4-4. 일반적인 부모 노드로의 키 승급
      Node* p = node->parent;
      auto pIt = std::upper_bound(p->keys.begin(), p->keys.end(), upKey);
      size_t pIdx = std::distance(p->keys.begin(), pIt);

      // 부모 노드의 적절한 위치에 승급된 키와 새 노드 포인터를 삽입
      p->keys.insert(pIt, upKey);
      p->children.insert(p->children.begin() + pIdx + 1, newNode);
      node = p;  // 부모 노드도 degree를 초과했는지 확인하기 위해 검사 대상을 부모로 변경
    }
  }
  
}

// B+Tree Get operation
bool BPlusTree::Get(int key, std::string* value) const {
  // code
  
if (!root_) return false;

// 1. 루트부터 리프 노드까지 트리를 타고 내려감 
  Node* curr = root_;
  while (!curr->is_leaf) {
    auto it = std::upper_bound(curr->keys.begin(), curr->keys.end(), key);
    curr = curr->children[std::distance(curr->keys.begin(), it)];
  }

  // 2. 리프 노드 내에서 이진 탐색으로 키를 찾음
  auto it = std::lower_bound(curr->keys.begin(), curr->keys.end(), key);
  if (it != curr->keys.end() && *it == key) {
    if (value) *value = curr->values[std::distance(curr->keys.begin(), it)];
    return true;  // 데이터 발견
  }
  
  return false;  // 해당 키가 트리에 존재하지 않음
}

// B+Tree Range Scan operation
std::vector<std::pair<int, std::string>>
BPlusTree::RangeScan(int start_key, int end_key) const {
  std::vector<std::pair<int, std::string>> out;

  // code

if (!root_) return out;

// 1. start_key가 위치할 수 있는 첫 번째 리프 노드를 찾음
  Node* curr = root_;
  while (!curr->is_leaf) {
    auto it = std::upper_bound(curr->keys.begin(), curr->keys.end(), start_key);
    curr = curr->children[std::distance(curr->keys.begin(), it)];
  }
  // 2. 리프 노드의 next 포인터를 타고 가며 범위 내의 데이터를 수집 
  while (curr) {
    for (size_t i = 0; i < curr->keys.size(); ++i) {
      if (curr->keys[i] >= start_key && curr->keys[i] <= end_key)
        out.push_back({curr->keys[i], curr->values[i]});

        // 범위를 초과하는 키를 만나면 불필요한 스캔을 즉시 중단
      if (curr->keys[i] > end_key) return out;
    }
    curr = curr->next;  // 우측 리프 노드로 이동
  }
 

  return out;
}

// B+Tree Delete operation. In-place update로 진행 됨으로, 실제 노드 삭제가
// 진행되야함
bool BPlusTree::Delete(int key) {

  // code

if (!root_) return false;

// 1. 삭제할 키가 있는 리프 노드 탐색
  Node* leaf = root_;
  while (!leaf->is_leaf) {
    auto it = std::upper_bound(leaf->keys.begin(), leaf->keys.end(), key);
    leaf = leaf->children[std::distance(leaf->keys.begin(), it)];
  }

  // 2. 리프 노드 내에서 키 검색 및 제거
  auto it = std::find(leaf->keys.begin(), leaf->keys.end(), key);
  if (it == leaf->keys.end()) return false;  // 삭제할 키가 존재하지 않음
  size_t dIdx = std::distance(leaf->keys.begin(), it);
  leaf->keys.erase(it); leaf->values.erase(leaf->values.begin() + dIdx);

  // 3. 상향식 트리 재조정 
  Node* curr = leaf;
  size_t min_k = (degree_ + 1) / 2 - 1; // B+Tree 성질을 유지하기 위한 최소 키 개수

  // 현재 노드가 최소 키 개수를 만족하지 못하고, 루트가 아닌 동안 반복
  while (curr != root_ && curr->keys.size() < min_k) {
    Node* p = curr->parent;
    size_t sIdx = 0;

    // 부모 노드 내에서 현재 노드의 인덱스를 파악
    while (sIdx < p->children.size() && p->children[sIdx] != curr) sIdx++;

    // 좌/우 형제 노드 파악
    Node *L = (sIdx > 0) ? p->children[sIdx - 1] : nullptr;
    Node *R = (sIdx < p->children.size() - 1) ? p->children[sIdx + 1] : nullptr;


    // 전략 1: 왼쪽 형제에게서 키를 빌려옴 
    if (L && L->keys.size() > min_k) {
      if (curr->is_leaf) {
        curr->keys.insert(curr->keys.begin(), L->keys.back());
        curr->values.insert(curr->values.begin(), L->values.back());
        L->keys.pop_back(); L->values.pop_back();
        p->keys[sIdx - 1] = curr->keys[0];  // 부모의 라우팅 키 업데이트
      } else {
        curr->keys.insert(curr->keys.begin(), p->keys[sIdx - 1]);
        p->keys[sIdx - 1] = L->keys.back();
        curr->children.insert(curr->children.begin(), L->children.back());
        curr->children[0]->parent = curr;
        L->keys.pop_back(); L->children.pop_back();
      }
      return true;  // 균형이 맞춰지면 삭제 로직 종료

      // 전략 2: 오른쪽 형제에게서 키를 빌려옴 
    } else if (R && R->keys.size() > min_k) { 
      if (curr->is_leaf) {
        curr->keys.push_back(R->keys[0]);
        curr->values.push_back(R->values[0]);
        R->keys.erase(R->keys.begin()); R->values.erase(R->values.begin());
        p->keys[sIdx] = R->keys[0];  // 부모의 라우팅 키 업데이트
      } else {
        curr->keys.push_back(p->keys[sIdx]);
        p->keys[sIdx] = R->keys[0];
        curr->children.push_back(R->children[0]);
        curr->children.back()->parent = curr;
        R->keys.erase(R->keys.begin()); R->children.erase(R->children.begin());
      }
      return true;  // 균형이 맞춰지면 삭제 로직 종료

      // 전략 3: 양쪽 형제 모두 빌려줄 여유가 없다면 병합 진행
    } else { 
      // 왼쪽 형제와 병합
      if (L) {
        if (curr->is_leaf) {
          L->keys.insert(L->keys.end(), curr->keys.begin(), curr->keys.end());
          L->values.insert(L->values.end(), curr->values.begin(), curr->values.end());
          L->next = curr->next;  // Linked List 갱신
        } else {
          L->keys.push_back(p->keys[sIdx - 1]);   // 부모 키를 내림
          L->keys.insert(L->keys.end(), curr->keys.begin(), curr->keys.end());
          for (Node* c : curr->children) { L->children.push_back(c); c->parent = L; }
        }

        // 부모에서 현재 노드로 가는 포인터와 라우팅 키 제거
        p->keys.erase(p->keys.begin() + (sIdx - 1));
        p->children.erase(p->children.begin() + sIdx);
        delete curr; // 불필요해진 현재 노드 메모리 반환

        // 오른쪽 형제와 병합
      } else if (R) {
        if (curr->is_leaf) {
          curr->keys.insert(curr->keys.end(), R->keys.begin(), R->keys.end());
          curr->values.insert(curr->values.end(), R->values.begin(), R->values.end());
          curr->next = R->next;
        } else {
          curr->keys.push_back(p->keys[sIdx]);  // 부모 키를 내림
          curr->keys.insert(curr->keys.end(), R->keys.begin(), R->keys.end());
          for (Node* c : R->children) { curr->children.push_back(c); c->parent = curr; }
        }
        p->keys.erase(p->keys.begin() + sIdx);
        p->children.erase(p->children.begin() + sIdx + 1);
        delete R;  // 병합 흡수된 우측 형제 노드 삭제
      }
      // 병합 후 부모 노드의 키 개수가 줄었으므로, 부모 노드를 타겟으로 다시 Underflow 검사
      curr = p;
    }
  }

  // 4. 트리의 높이 감소 처리 
  // 내부 노드인 루트의 키가 모두 사라진 경우 
  if (root_->keys.empty() && !root_->is_leaf) {
    Node* old = root_; root_ = root_->children[0]; // 유일한 자식을 새로운 루트로 승격
    root_->parent = nullptr; 
    delete old; 
  }// 리프 노드인 루트의 마지막 키마저 삭제된 경우 트리가 완전히 비워짐
  else if (root_->keys.empty()) { delete root_; root_ = nullptr; }
  return true;

}




