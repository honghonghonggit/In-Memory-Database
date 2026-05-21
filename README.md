## 🚀 Project Overview

본 프로젝트는 제공된 인메모리 스토리지 프레임워크를 기반으로, 데이터베이스의 핵심 인덱스 자료구조인 **SkipList**와 **B+Tree**를 직접 설계하고 구현한 프로젝트입니다.

### 🔥 주요 작업물 (직접 구현)

* **`In-Memory-Indexing/skiplist/skiplist.cc`, `In-Memory-Indexing/skiplist/memdb.cc`** : LSM-Tree 구조의 MemTable 로직 구현
* **`In-Memory-Indexing/bptree/bptree.h`, `In-Memory-Indexing/bptree/bptree.cc`** : In-place Update 방식의 B+Tree 엔진 구현

---

## 🛠️ Implementation Details

### 1. SkipList-based MemTable (LSM-Tree)
LSM-Tree의 Write Buffer(MemTable) 역할을 수행하며, 논리적 삭제 및 버전 관리를 지원하는 구조입니다.

* **주요 파일:** `In-Memory-Indexing/skiplist/skiplist.cc`, `In-Memory-Indexing/skiplist/memdb.cc`
* **핵심 기능:** Tombstone 메커니즘, Random Level 기반 자가 균형, Mutable/Immutable MemTable 관리 정책

### 2. B+Tree Indexing Engine
압도적인 탐색 성능과 데이터 무결성을 보장하는 고성능 인덱싱 엔진입니다.

* **주요 파일:** `In-Memory-Indexing/bptree/bptree.h`, `In-Memory-Indexing/bptree/bptree.cc`
* **핵심 기능:** 하향식 탐색 및 삽입, 상향식 노드 분할(Split), Underflow 시 형제 노드 차용(Borrow) 및 병합(Merge)

---

## 💻 빌드 및 컴파일

bptree, skiplist 디렉토리에서 `Makefile`을 통해 빌드 및 테스트를 수행합니다.

```bash
# 1. 기존 빌드 파일 삭제
make clean

# 2. 소스코드 컴파일 및 실행 파일 생성
make

# 3. GoogleTest 기반 통합 테스트 실행
./memdb_test

```

## 📁 Directory Structure

* **`In-Memory-Indexing/`**
    * 📂 `bptree.h` & `bptree.cc`: B+Tree 아키텍처 및 핵심 알고리즘 수록
    * 📂 `skiplist.cc` & `memdb.cc`: SkipList 기반 MemTable 및 메모리 관리 로직 수록
* **`googletest/`**: 유닛 테스트를 위한 프레임워크
* **`README.md`**: 프로젝트 개요 및 사용법 가이드

