#pragma once
#include <filesystem>
#include <random>
#include <string>
#include <vector>

class Playlist {
public:
  enum class Repeat { Off, All, One };

  static bool isVideoFile(const std::filesystem::path &path);

  size_t addFile(const std::filesystem::path &path);
  size_t addFolder(const std::filesystem::path &folder, bool recursive = true);

  void clear();
  void remove(int index);
  void replace(int index, const std::filesystem::path &path);

  int size() const { return static_cast<int>(m_items.size()); }
  bool empty() const { return m_items.empty(); }
  const std::filesystem::path &item(int index) const {
    return m_items[static_cast<size_t>(index)];
  }

  int current() const { return m_current; }

private:
  void reshuffle();

  std::vector<std::filesystem::path> m_items;
  std::vector<int> m_order;
  int m_current = -1;
  Repeat m_repeat = Repeat::All;
  bool m_shuffle = false;
  std::mt19937 m_rng{std::random_device{}()};
};
