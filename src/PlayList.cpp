#include "PlayList.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <numeric>

namespace fs = std::filesystem;

namespace {
fs::path absolutePath(const fs::path &path) {
  std::error_code ec;
  fs::path absolute = fs::weakly_canonical(fs::absolute(path, ec), ec);
  return ec ? path : absolute;
}

std::string lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return s;
}

bool naturalLess(const std::string &a, const std::string &b) {
  size_t i = 0, j = 0;
  while (i < a.size() && j < b.size()) {
    const auto ca = static_cast<unsigned char>(a[i]);
    const auto cb = static_cast<unsigned char>(b[j]);
    if (std::isdigit(ca) && std::isdigit(cb)) {
      size_t ei = i, ej = j;
      while (ei < a.size() && std::isdigit(static_cast<unsigned char>(a[ei])))
        ++ei;
      while (ej < b.size() && std::isdigit(static_cast<unsigned char>(b[ej])))
        ++ej;

      std::string_view na(a.data() + i, ei - i), nb(b.data() + j, ej - j);
      while (na.size() > 1 && na.front() == '0')
        na.remove_prefix(1);
      while (nb.size() > 1 && nb.front() == '0')
        nb.remove_prefix(1);
      if (na.size() != nb.size()) {
        return na.size() < nb.size();
      }
      if (na != nb) {
        return na < nb;
      }
      j = ei;
      j = ej;
      continue;
    }
    const int la = std::tolower(ca), lb = std::tolower(cb);
    if (la != lb)
      return la < lb;
    ++i;
    ++j;
  }
  return a.size() - i < b.size() - j;
}

} // namespace

bool Playlist::isVideoFile(const fs::path &path) {
  static const std::array<const char *, 17> exts = {
      ".mp4", "mkv",   ".webm", ".mov",  "avi", ".m4v", "wmv",  "flv",
      ".mpg", ".mpeg", ".ts",   ".m2ts", "3gp", ".ogv", ".gif", "vob"};
  const std::string ext = lower(path.extension().string());
  return std::find(exts.begin(), exts.end(), ext) != exts.end();
}

size_t Playlist::addFile(const fs::path &path) {
  std::error_code ec;
  if (!fs::is_regular_file(path, ec) || indexOf(path) >= 0)
    return 0;

  m_items.push_back(absolutePath(path));
  m_order.push_back(static_cast<int>(m_items.size()) - 1);
  if (m_shuffle && m_order.size() > 1) {
    std::uniform_int_distribution<size_t> d(0, m_order.size() - 1);
    std::swap(m_order.back(), m_order[d(m_rng)]);
  }
  return 1;
}

size_t Playlist::addFolder(const fs::path &folder, bool recursive) {
  std::vector<fs::path> found;
  std::error_code ec;
  const auto opts = fs::directory_options::skip_permission_denied;
  if (recursive) {
    for (fs::recursive_directory_iterator it(folder, opts, ec), end;
         !ec && it != end; it.increment(ec))
      if (it->is_regular_file(ec) && isVideoFile(it->path()))
        found.push_back(it->path());
  } else {
    for (fs::directory_iterator it(folder, opts, ec), end; !ec && it != end;
         it.increment(ec))
      if (it->is_regular_file(ec) && isVideoFile(it->path()))
        found.push_back(it->path());
  }
  std::sort(found.begin(), found.end(),
            [](const fs::path &a, const fs::path &b) {
              return naturalLess(a.generic_string(), b.generic_string());
            });
  size_t added = 0;
  for (const auto &p : found)
    added += addFile(p);
  return added;
}

void Playlist::clear() {
  m_items.clear();
  m_order.clear();
  m_current = -1;
}
