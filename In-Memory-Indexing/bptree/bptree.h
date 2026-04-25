#ifndef LAB2_BPTREE_H
#define LAB2_BPTREE_H

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

// 필요시 내부 function, 변수 등 선언 가능

class BPlusTree {
public:
  explicit BPlusTree(int degree = 4);
  ~BPlusTree();

  BPlusTree(const BPlusTree&) = delete;
  BPlusTree& operator=(const BPlusTree&) = delete;

  void Put(int key, const std::string& value);
  bool Get(int key, std::string* value) const;
  bool Delete(int key);
  std::vector<std::pair<int, std::string>> RangeScan(int start_key,
                                                     int end_key) const;



private: // B+Tree의 각 마디를 구성하는 노드 구조체
  struct Node {
    // 해당 노드가 최하단 리프 노드인지 경로를 안내하는 내부 노드인지 구분
    bool is_leaf; 

    // Split, Merge 시 상위 노드로 거슬러 올라가기 위한 부모 포인터
    Node *parent, *next;


    std::vector<int> keys;
    std::vector<Node*> children;     // Internal용
    std::vector<std::string> values; // Leaf용

    // 노드 생성자: 리프 여부를 인자로 받아 초기화하며, 포인터들은 안전하게 nullptr로 시작
    Node(bool leaf) : is_leaf(leaf), parent(nullptr), next(nullptr) {}
  };
  Node* root_; // 트리의 시작점인 루트 노드 포인터
  int degree_; // B+Tree의 차수(Degree): 한 노드가 가질 수 있는 최대 자식 수 및 키 개수를 결정하는 기준
};


#endif // LAB2_BPTREE_H

