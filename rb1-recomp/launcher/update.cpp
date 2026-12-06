#include "update.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <sstream>
#include <thread>

#include "json.h"
#include "platform.h"

namespace launcher {

namespace {

std::string Lower(std::string text) {
  for (char& c : text) {
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  }
  return text;
}

std::string Trim(const std::string& text) {
  const size_t begin = text.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) return {};
  const size_t end = text.find_last_not_of(" \t\r\n");
  return text.substr(begin, end - begin + 1);
}

void EraseAll(std::string& text, const std::string& mark) {
  for (size_t at = text.find(mark); at != std::string::npos; at = text.find(mark, at)) {
    text.erase(at, mark.size());
  }
}

// The first two lines with text of the notes of a release, without headings or Markdown marks.
std::string ShortNotes(const std::string& body) {
  std::istringstream stream(body);
  std::string line, result;
  int lines = 0;
  while (lines < 2 && std::getline(stream, line)) {
    line = Trim(line);
    if (!line.empty() && line[0] == '#') continue;
    while (!line.empty() && (line[0] == '-' || line[0] == '*' || line[0] == '>' || line[0] == '+')) {
      line = Trim(line.substr(1));
    }
    EraseAll(line, "**");
    EraseAll(line, "__");
    line.erase(std::remove(line.begin(), line.end(), '`'), line.end());
    if (line.empty()) continue;
    if (line.size() > 160) line = line.substr(0, 157) + "...";
    if (!result.empty()) result += '\n';
    result += line;
    ++lines;
  }
  return result;
}

// The folders and files of the user that an update never touches.
bool Kept(const fs::path& relative, const fs::path& destination) {
  const std::string first = Lower(ToUtf8(*relative.begin()));
  if (first == "assets" || first == "userdata" || first == "logs" || first == "captures" ||
      first == "profiles" || first == ".update") {
    return true;
  }
  std::error_code error;
  return Lower(ToUtf8(relative)) == "rb1.toml" && fs::exists(destination, error);
}

bool ReplaceFile(const fs::path& source, const fs::path& destination) {
  std::error_code error;
  fs::create_directories(destination.parent_path(), error);
  fs::path temporary = destination;
  temporary += ".new";
  if (!fs::copy_file(source, temporary, fs::copy_options::overwrite_existing, error)) return false;
  fs::permissions(temporary, fs::status(source, error).permissions(), error);
  fs::rename(temporary, destination, error);
  if (!error) return true;
  // Windows: a file in use (this program) can't be replaced, but it can be renamed.
  fs::path old = destination;
  old += ".old";
  fs::remove(old, error);
  fs::rename(destination, old, error);
  if (error) return false;
  fs::rename(temporary, destination, error);
  return !error;
}

}  // namespace

bool ReadVersionInfo(const fs::path& dir, VersionInfo& info) {
  std::ifstream file(dir / "version.json", std::ios::binary);
  if (!file) return false;
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  Json document;
  if (!Json::Parse(text, document) || document.type != Json::Type::kObject) return false;
  info.version = document.Str("version");
  info.package = Lower(document.Str("package"));
  info.repo = document.Str("repo");
  return !info.version.empty() && !info.package.empty() && !info.repo.empty();
}

int CompareVersions(const std::string& a, const std::string& b) {
  auto parts = [](std::string text) {
    if (!text.empty() && (text[0] == 'v' || text[0] == 'V')) text.erase(0, 1);
    std::vector<long> numbers;
    std::istringstream stream(text);
    std::string part;
    while (std::getline(stream, part, '.')) numbers.push_back(std::strtol(part.c_str(), nullptr, 10));
    return numbers;
  };
  std::vector<long> x = parts(a), y = parts(b);
  const size_t count = std::max(x.size(), y.size());
  x.resize(count);
  y.resize(count);
  for (size_t i = 0; i < count; ++i) {
    if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  }
  return 0;
}

bool FindUpdate(const VersionInfo& current, Release& release, std::string& error) {
  const std::string curl = FindProgram("curl");
  if (curl.empty()) {
    error = L("No se encuentra curl para conectarse.", "curl isn't available to connect.");
    return false;
  }
  // "repo" is owner/name on GitHub; a full address (a local server) is for tests.
  const std::string api = current.repo.rfind("http", 0) == 0
                              ? current.repo
                              : "https://api.github.com/repos/" + current.repo;
  std::string answer;
  const int code = Run({curl, "-sSL", "--connect-timeout", "3", "--max-time", "5", "-H", "Accept: application/vnd.github+json",
                        "-H", "User-Agent: rb1-launcher", api + "/releases/latest"},
                       &answer);
  Json document;
  if (code != 0 || !Json::Parse(answer, document) || document.type != Json::Type::kObject) {
    error = L("No se pudo consultar GitHub (sin conexión).", "GitHub couldn't be reached (no connection).");
    return false;
  }
  const std::string tag = document.Str("tag_name");
  if (tag.empty()) {
    error = L("No hay versiones publicadas a la vista.", "No published version can be seen.");
    return false;
  }
  release.version = tag[0] == 'v' || tag[0] == 'V' ? tag.substr(1) : tag;
  if (CompareVersions(release.version, current.version) <= 0) return false;
  const std::string prefix = "rb1-" + current.package + "-";
  if (const Json* assets = document.Get("assets")) {
    for (const Json& asset : assets->array) {
      const std::string name = asset.Str("name");
      if (Lower(name).rfind(prefix, 0) == 0) {
        release.asset_name = name;
        release.asset_url = asset.Str("browser_download_url");
        release.asset_size = uint64_t(asset.Num("size"));
        break;
      }
    }
  }
  if (release.asset_url.empty()) {
    error = L("La versión nueva aún no tiene paquete para este sistema.",
              "The new version has no package for this system yet.");
    return false;
  }
  release.title = document.Str("name");
  release.notes = ShortNotes(document.Str("body"));
  return true;
}

std::vector<std::string> GameCommand(const fs::path& dir) {
#if defined(_WIN32)
  return {ToUtf8(dir / "rb1.exe")};
#else
  std::error_code error;
  if (fs::exists(dir / "rb1.sh", error)) return {"/bin/sh", ToUtf8(dir / "rb1.sh")};
  return {ToUtf8(dir / "rb1")};
#endif
}

void CleanOldFiles(const fs::path& dir) {
  std::error_code error;
  for (fs::recursive_directory_iterator it(dir, error), end; !error && it != end; it.increment(error)) {
    const std::string name = Lower(ToUtf8(it->path().filename()));
    if (it->is_directory(error) && (name == "assets" || name == "userdata" || name == "logs")) {
      it.disable_recursion_pending();
      continue;
    }
    if (it->is_regular_file(error) && name.size() > 4 && name.ends_with(".old")) {
      std::error_code remove_error;
      fs::remove(it->path(), remove_error);
    }
  }
  fs::remove_all(dir / ".update", error);
}

void RunUpdate(const UpdateRequest& request, Task& task) {
  const fs::path dir = ExeDir();
  if (request.wait_pid > 0) {
    task.SetStage(L("Esperando a que se cierre el juego...", "Waiting for the game to close..."));
    WaitForPid(request.wait_pid);
  }

  const std::string curl = FindProgram("curl");
  const std::string tar = FindProgram("tar");
  if (curl.empty() || tar.empty()) {
    return task.Fail(L("Faltan curl o tar en el sistema.", "curl or tar are missing in the system."));
  }
  const fs::path work = dir / ".update";
  std::error_code error;
  fs::remove_all(work, error);
  fs::create_directories(work / "files", error);
  if (error) return task.Fail(L("No se puede escribir en la carpeta del juego.", "Can't write to the folder of the game."));

  task.SetStage(L("Descargando la versión ", "Downloading version ") + request.version + "...");
  const fs::path package = work / FromUtf8(request.name);
  Process download;
  if (!download.Start({curl, "-sSL", "--fail", "--retry", "2", "-o", ToUtf8(package), request.url})) {
    return task.Fail(L("No se pudo iniciar la descarga.", "The download couldn't start."));
  }
  int code = -1;
  while (!download.Finished(&code)) {
    if (request.size) {
      const uint64_t size = fs::file_size(package, error);
      if (!error) task.fraction = 0.9f * float(double(std::min(size, request.size)) / double(request.size));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  if (code != 0 || (request.size && fs::file_size(package, error) != request.size)) {
    return task.Fail(L("La descarga falló. Inténtalo más tarde.", "The download failed. Try again later."));
  }

  task.SetStage(L("Instalando...", "Installing..."));
  const fs::path files = work / "files";
  if (Run({tar, "-xf", ToUtf8(package), "-C", ToUtf8(files)}) != 0) {
    return task.Fail(L("No se pudo descomprimir el paquete.", "The package couldn't be extracted."));
  }
  // The packages have one folder (RB1-Windows...) with everything.
  fs::path source = files;
  {
    std::vector<fs::path> children;
    for (const auto& entry : fs::directory_iterator(files, error)) children.push_back(entry.path());
    if (children.size() == 1 && fs::is_directory(children[0], error)) source = children[0];
  }
  std::vector<fs::path> sources;
  for (fs::recursive_directory_iterator it(source, error), end; !error && it != end; it.increment(error)) {
    if (it->is_regular_file(error)) sources.push_back(it->path());
  }
  if (sources.empty()) return task.Fail(L("El paquete está vacío.", "The package is empty."));
  size_t done = 0;
  for (const fs::path& file : sources) {
    const fs::path relative = fs::relative(file, source, error);
    const fs::path destination = dir / relative;
    if (!Kept(relative, destination) && !ReplaceFile(file, destination)) {
      return task.Fail(L("No se pudo reemplazar ", "Couldn't replace ") + ToUtf8(relative) + ".");
    }
    task.fraction = 0.9f + 0.1f * float(++done) / float(sources.size());
  }
  fs::remove_all(work, error);

  task.fraction = 1.0f;
  task.SetStage(L("Actualizado a la versión ", "Updated to version ") + request.version + ".");
  if (request.then == "game") {
    Start(GameCommand(dir));
  } else if (request.then == "launcher") {
    Start({ToUtf8(ExePath())});
  }
  task.finished = true;
}

}  // namespace launcher
