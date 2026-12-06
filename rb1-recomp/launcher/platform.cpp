#include "platform.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace launcher {

namespace {
bool spanish_ = true;
}  // namespace

void SetSpanish(bool spanish) { spanish_ = spanish; }
bool Spanish() { return spanish_; }

std::string ToUtf8(const fs::path& path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

fs::path FromUtf8(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }

#if defined(_WIN32)

namespace {

std::wstring Wide(const std::string& text) {
  if (text.empty()) return {};
  const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
  std::wstring result(size_t(size), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), result.data(), size);
  return result;
}

// One argument of a command line, quoted as CommandLineToArgvW expects.
void AppendArgument(std::wstring& line, const std::wstring& argument) {
  if (!line.empty()) line += L' ';
  if (!argument.empty() && argument.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
    line += argument;
    return;
  }
  line += L'"';
  for (size_t i = 0;; ++i) {
    size_t backslashes = 0;
    while (i < argument.size() && argument[i] == L'\\') {
      ++i;
      ++backslashes;
    }
    if (i == argument.size()) {
      line.append(backslashes * 2, L'\\');
      break;
    }
    if (argument[i] == L'"') {
      line.append(backslashes * 2 + 1, L'\\');
    } else {
      line.append(backslashes, L'\\');
    }
    line += argument[i];
  }
  line += L'"';
}

std::wstring CommandLine(const std::vector<std::string>& args) {
  std::wstring line;
  for (const std::string& argument : args) AppendArgument(line, Wide(argument));
  return line;
}

HANDLE NullHandle() {
  SECURITY_ATTRIBUTES attributes = {sizeof(attributes), nullptr, TRUE};
  return CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                     &attributes, OPEN_EXISTING, 0, nullptr);
}

}  // namespace

fs::path ExePath() {
  std::wstring buffer(32768, L'\0');
  const DWORD size = GetModuleFileNameW(nullptr, buffer.data(), DWORD(buffer.size()));
  buffer.resize(size);
  return fs::path(buffer);
}

std::string FindProgram(const std::string& name) {
  wchar_t system[MAX_PATH] = {};
  if (GetSystemDirectoryW(system, MAX_PATH)) {
    const fs::path candidate = fs::path(system) / Wide(name + ".exe");
    std::error_code error;
    if (fs::is_regular_file(candidate, error)) return ToUtf8(candidate);
  }
  wchar_t found[MAX_PATH] = {};
  if (SearchPathW(nullptr, Wide(name).c_str(), L".exe", MAX_PATH, found, nullptr)) {
    return ToUtf8(fs::path(found));
  }
  return {};
}

int Run(const std::vector<std::string>& args, std::string* output) {
  SECURITY_ATTRIBUTES attributes = {sizeof(attributes), nullptr, TRUE};
  HANDLE read_pipe = nullptr, write_pipe = nullptr;
  if (!CreatePipe(&read_pipe, &write_pipe, &attributes, 0)) return -1;
  SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);
  HANDLE null_handle = NullHandle();
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = null_handle;
  startup.hStdOutput = write_pipe;
  startup.hStdError = null_handle;
  PROCESS_INFORMATION info = {};
  std::wstring line = CommandLine(args);
  const BOOL started = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE,
                                      CREATE_NO_WINDOW, nullptr, nullptr, &startup, &info);
  CloseHandle(write_pipe);
  CloseHandle(null_handle);
  if (!started) {
    CloseHandle(read_pipe);
    return -1;
  }
  char buffer[16384];
  DWORD read = 0;
  while (ReadFile(read_pipe, buffer, sizeof(buffer), &read, nullptr) && read) {
    if (output) output->append(buffer, read);
  }
  CloseHandle(read_pipe);
  WaitForSingleObject(info.hProcess, INFINITE);
  DWORD code = DWORD(-1);
  GetExitCodeProcess(info.hProcess, &code);
  CloseHandle(info.hThread);
  CloseHandle(info.hProcess);
  return int(code);
}

bool Start(const std::vector<std::string>& args) {
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  PROCESS_INFORMATION info = {};
  std::wstring line = CommandLine(args);
  const fs::path folder = FromUtf8(args.at(0)).parent_path();
  if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE,
                      CREATE_NEW_PROCESS_GROUP, nullptr,
                      folder.empty() ? nullptr : folder.c_str(), &startup, &info)) {
    return false;
  }
  CloseHandle(info.hThread);
  CloseHandle(info.hProcess);
  return true;
}

Process::~Process() {
  if (handle_) CloseHandle(HANDLE(handle_));
}

bool Process::Start(const std::vector<std::string>& args) {
  HANDLE null_handle = NullHandle();
  STARTUPINFOW startup = {};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = null_handle;
  startup.hStdOutput = null_handle;
  startup.hStdError = null_handle;
  PROCESS_INFORMATION info = {};
  std::wstring line = CommandLine(args);
  const BOOL started = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE,
                                      CREATE_NO_WINDOW, nullptr, nullptr, &startup, &info);
  CloseHandle(null_handle);
  if (!started) return false;
  CloseHandle(info.hThread);
  handle_ = info.hProcess;
  pid_ = info.dwProcessId;
  return true;
}

bool Process::Finished(int* exit_code) {
  if (!handle_) return true;
  if (WaitForSingleObject(HANDLE(handle_), 0) != WAIT_OBJECT_0) return false;
  DWORD code = DWORD(-1);
  GetExitCodeProcess(HANDLE(handle_), &code);
  if (exit_code) *exit_code = int(code);
  return true;
}

void Process::Kill() {
  if (handle_) TerminateProcess(HANDLE(handle_), 1);
}

int64_t CurrentPid() { return int64_t(GetCurrentProcessId()); }

void WaitForPid(int64_t pid) {
  HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, DWORD(pid));
  if (!process) return;
  WaitForSingleObject(process, 5 * 60 * 1000);
  CloseHandle(process);
}

#else

namespace {

std::vector<char*> Argv(const std::vector<std::string>& args) {
  std::vector<char*> argv;
  for (const std::string& argument : args) argv.push_back(const_cast<char*>(argument.c_str()));
  argv.push_back(nullptr);
  return argv;
}

void RedirectToNull(int fd) {
  const int null_fd = open("/dev/null", O_RDWR);
  if (null_fd >= 0) {
    dup2(null_fd, fd);
    close(null_fd);
  }
}

}  // namespace

fs::path ExePath() {
  std::error_code error;
  return fs::read_symlink("/proc/self/exe", error);
}

std::string FindProgram(const std::string& name) {
  const char* path = std::getenv("PATH");
  std::string list = path ? path : "/usr/local/bin:/usr/bin:/bin";
  size_t start = 0;
  while (start <= list.size()) {
    const size_t end = list.find(':', start);
    const std::string folder = list.substr(start, end == std::string::npos ? std::string::npos : end - start);
    if (!folder.empty()) {
      const std::string candidate = folder + "/" + name;
      if (access(candidate.c_str(), X_OK) == 0) return candidate;
    }
    if (end == std::string::npos) break;
    start = end + 1;
  }
  return {};
}

int Run(const std::vector<std::string>& args, std::string* output) {
  int fds[2];
  if (pipe(fds) != 0) return -1;
  const pid_t pid = fork();
  if (pid < 0) {
    close(fds[0]);
    close(fds[1]);
    return -1;
  }
  if (pid == 0) {
    dup2(fds[1], STDOUT_FILENO);
    close(fds[0]);
    close(fds[1]);
    RedirectToNull(STDIN_FILENO);
    RedirectToNull(STDERR_FILENO);
    std::vector<char*> argv = Argv(args);
    execvp(argv[0], argv.data());
    _exit(127);
  }
  close(fds[1]);
  char buffer[16384];
  for (;;) {
    const ssize_t read_size = read(fds[0], buffer, sizeof(buffer));
    if (read_size < 0 && errno == EINTR) continue;
    if (read_size <= 0) break;
    if (output) output->append(buffer, size_t(read_size));
  }
  close(fds[0]);
  int status = 0;
  while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
  }
  if (!WIFEXITED(status)) return -1;
  const int code = WEXITSTATUS(status);
  return code == 127 ? -1 : code;
}

bool Start(const std::vector<std::string>& args) {
  const pid_t pid = fork();
  if (pid < 0) return false;
  if (pid == 0) {
    // A grandchild, so that it isn't a zombie of this process.
    setsid();
    if (fork() != 0) _exit(0);
    const fs::path folder = fs::path(args.at(0)).parent_path();
    if (!folder.empty() && chdir(folder.c_str()) != 0) {
    }
    RedirectToNull(STDIN_FILENO);
    std::vector<char*> argv = Argv(args);
    execvp(argv[0], argv.data());
    _exit(127);
  }
  int status = 0;
  while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
  }
  return true;
}

Process::~Process() {}

bool Process::Start(const std::vector<std::string>& args) {
  const pid_t pid = fork();
  if (pid < 0) return false;
  if (pid == 0) {
    RedirectToNull(STDIN_FILENO);
    RedirectToNull(STDOUT_FILENO);
    RedirectToNull(STDERR_FILENO);
    std::vector<char*> argv = Argv(args);
    execvp(argv[0], argv.data());
    _exit(127);
  }
  pid_ = pid;
  handle_ = reinterpret_cast<void*>(1);
  return true;
}

bool Process::Finished(int* exit_code) {
  if (!handle_) return true;
  int status = 0;
  const pid_t result = waitpid(pid_t(pid_), &status, WNOHANG);
  if (result == 0) return false;
  if (exit_code) *exit_code = result > 0 && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  handle_ = nullptr;
  return true;
}

void Process::Kill() {
  if (handle_) kill(pid_t(pid_), SIGTERM);
}

int64_t CurrentPid() { return int64_t(getpid()); }

void WaitForPid(int64_t pid) {
  const auto until = std::chrono::steady_clock::now() + std::chrono::minutes(5);
  while (std::chrono::steady_clock::now() < until) {
    if (kill(pid_t(pid), 0) != 0 && errno == ESRCH) return;
    // Ended but not yet collected by its parent (a zombie).
    char path[64];
    std::snprintf(path, sizeof(path), "/proc/%lld/stat", static_cast<long long>(pid));
    if (FILE* file = std::fopen(path, "r")) {
      char stat[512] = {};
      const size_t size = std::fread(stat, 1, sizeof(stat) - 1, file);
      std::fclose(file);
      const char* end = std::strrchr(stat, ')');
      if (size && end && end[1] == ' ' && end[2] == 'Z') return;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
}

#endif

}  // namespace launcher
