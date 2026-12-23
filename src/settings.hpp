#pragma once

#include "ColorGrading.hpp"
#include <string>
#include <utility>
#include <vector>

enum class FitMode : int { Fit = 0, Fill = 1, Stretch = 2 };

enum class PresentPrefernce : int { LowLatency = 0, VSync = 1, Immediate = 2 };

struct Settings {
  Settings();
  ~Settings();

  bool load(const std::string &path);
  bool save(const std::string &path) const;
};
