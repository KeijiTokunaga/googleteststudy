#pragma once

#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace vts_common {

struct CliResult {
  int exit_code = -1;
  bool signaled = false;
  std::string stdout_text;
  std::string stderr_text;
};

inline void TrimTrailingNewline(std::string& s) {
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) {
    s.pop_back();
  }
}

// 独立した CLI バイナリを別プロセスで起動し、終了コード・標準出力・標準エラーを取得する
inline CliResult RunCliBinary(const std::string& exe_path,
                              const std::vector<std::string>& args) {
  int out_pipe[2] = {-1, -1};
  int err_pipe[2] = {-1, -1};
  if (::pipe(out_pipe) < 0 || ::pipe(err_pipe) < 0) {
    if (out_pipe[0] >= 0) ::close(out_pipe[0]);
    if (out_pipe[1] >= 0) ::close(out_pipe[1]);
    throw std::runtime_error("Failed to create pipes");
  }

  const pid_t pid = ::fork();
  if (pid < 0) {
    ::close(out_pipe[0]);
    ::close(out_pipe[1]);
    ::close(err_pipe[0]);
    ::close(err_pipe[1]);
    throw std::runtime_error("Failed to fork CLI binary");
  }

  if (pid == 0) {
    ::close(out_pipe[0]);
    ::close(err_pipe[0]);
    ::dup2(out_pipe[1], STDOUT_FILENO);
    ::dup2(err_pipe[1], STDERR_FILENO);
    ::close(out_pipe[1]);
    ::close(err_pipe[1]);

    std::vector<char*> argv;
    argv.reserve(args.size() + 2);
    argv.push_back(const_cast<char*>(exe_path.c_str()));
    for (const auto& arg : args) {
      argv.push_back(const_cast<char*>(arg.c_str()));
    }
    argv.push_back(nullptr);

    ::execv(exe_path.c_str(), argv.data());
    ::_exit(127);
  }

  ::close(out_pipe[1]);
  ::close(err_pipe[1]);

  CliResult result;
  pollfd pfds[2]{};
  pfds[0].fd = out_pipe[0];
  pfds[0].events = POLLIN;
  pfds[1].fd = err_pipe[0];
  pfds[1].events = POLLIN;

  char buf[512];
  while (pfds[0].fd >= 0 || pfds[1].fd >= 0) {
    const int ready = ::poll(pfds, 2, 2000);
    if (ready <= 0) {
      break;
    }
    for (int i = 0; i < 2; ++i) {
      if (pfds[i].fd < 0) {
        continue;
      }
      if (pfds[i].revents & (POLLIN | POLLHUP)) {
        const ssize_t n = ::read(pfds[i].fd, buf, sizeof(buf));
        if (n > 0) {
          if (i == 0) {
            result.stdout_text.append(buf, static_cast<std::size_t>(n));
          } else {
            result.stderr_text.append(buf, static_cast<std::size_t>(n));
          }
        } else {
          ::close(pfds[i].fd);
          pfds[i].fd = -1;
        }
      }
    }
  }

  if (pfds[0].fd >= 0) ::close(pfds[0].fd);
  if (pfds[1].fd >= 0) ::close(pfds[1].fd);

  int status = 0;
  ::waitpid(pid, &status, 0);
  if (WIFEXITED(status)) {
    result.exit_code = WEXITSTATUS(status);
  } else if (WIFSIGNALED(status)) {
    result.signaled = true;
    result.exit_code = 128 + WTERMSIG(status);
  }

  TrimTrailingNewline(result.stdout_text);
  TrimTrailingNewline(result.stderr_text);
  return result;
}

}  // namespace vts_common
