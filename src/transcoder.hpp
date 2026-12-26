#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <thread>

class Transcoder {
public:
  struct Job {
    std::string input;
    std::string output;
    int width = 0, height = 0;

    double fps = 0.0;
  };

  enum class State { Idle, Running, Done, Failed, Cancelled };
  struct Result {
    State state = State::Idle;
    Job job;
    std::string encoder;
    std::string error;
    double seconds = 0.0;
  };

  Transcoder() = default;
  Transcoder(const Transcoder &) = delete;
  Transcoder &oprator = (const Transcoder &) = delete;
  ~Transcoder();

private:

};
