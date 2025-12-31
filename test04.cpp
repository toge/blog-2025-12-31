// key: string value: stringのベンチマーク

#include <map>
#include <flat_map>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <vector>

#include <cstdlib>
#include <random>

#include "celero/Celero.h"
#include "ankerl/unordered_dense.h"

CELERO_MAIN

auto constexpr COUNT = 10000;


template<typename T>
struct Fixture_STRING_STRING : celero::TestFixture {
  Fixture_STRING_STRING() {
    std::srand(20251231);
  }

  void setUp(const celero::TestFixture::ExperimentValue* experimentValue) override {
    (void)experimentValue;

    target_map.clear();
    target_keys.clear();

    for (int i = 0; i < COUNT; ++i) {
      auto const key = std::to_string((std::rand() << 10) + i);
      auto const value = std::to_string(std::rand());
      target_map.emplace(key, value);
      target_keys.push_back(key);
    }

    std::shuffle(
      target_keys.begin(),
      target_keys.end(),
      std::default_random_engine{static_cast<std::default_random_engine::result_type>(std::rand())}
    );
    target_keys.resize(target_keys.size() / 4);
  }

  T target_map;
  std::vector<typename T::key_type> target_keys;
};

template<typename T>
void loop_string_string(Fixture_STRING_STRING<T>* fixture) {
  auto target_map = fixture->target_map;

  for (auto const& key : fixture->target_keys) {
    auto node = target_map.extract(key);
    if (not node.empty()) {
      node.key() += std::to_string(COUNT);
      target_map.insert(std::move(node));
    }
  }
}


using container_t_01 = std::map<std::string, std::string>;
BASELINE_F(STRING_STRING, 01_STD_MAP, Fixture_STRING_STRING<container_t_01>, 30, 10) {
  loop_string_string(this);
}

using container_t_02 = std::flat_map<std::string, std::string>;
BENCHMARK_F(STRING_STRING, 02_STD_FLAT_MAP, Fixture_STRING_STRING<container_t_02>, 30, 10) {
  auto target_map = this->target_map;

  for (auto const& key : this->target_keys) {
    auto p = target_map.find(key);
    if (p != target_map.end()) {
      auto value = std::move(p->second);
      target_map.erase(p);      
      target_map.emplace(key + std::to_string(1000), std::move(value));
    }
  }
}

using container_t_03 = std::unordered_map<std::string, std::string>;
BENCHMARK_F(STRING_STRING, 03_STD_UNORDERED_MAP, Fixture_STRING_STRING<container_t_03>, 30, 10) {
  loop_string_string(this);
}

using container_t_04 = ankerl::unordered_dense::map<std::string, std::string>;
BENCHMARK_F(STRING_STRING, 04_UNORDERED_DENSE_MAP, Fixture_STRING_STRING<container_t_04>, 30, 10) {
  auto target_map = this->target_map;

  for (auto const& key : this->target_keys) {
    auto node = target_map.extract(key);
    if (node) {
      node->first += std::to_string(COUNT);
      target_map.insert(std::move(*node));
    }
  }
}

using container_t_05 = ankerl::unordered_dense::map<std::string, std::string>;
BENCHMARK_F(STRING_STRING, 05_UNORDERED_DENSE_MAP, Fixture_STRING_STRING<container_t_05>, 30, 10) {
  auto target_map = this->target_map;

  for (auto const& key : this->target_keys) {
    auto p = target_map.find(key);
    if (p != target_map.end()) {
      target_map.replace_key(p, key + std::to_string(COUNT));
    }
  }
}
