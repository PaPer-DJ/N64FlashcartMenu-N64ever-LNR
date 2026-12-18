#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <functional>
namespace lnr {
namespace fs=std::filesystem;
using Paths=std::vector<fs::path>;
using Notify=std::function<void(size_t,size_t,const fs::path&,const std::string&)>;
struct Report { unsigned ok=0, failed=0; };
Report convert(const Paths& sources, const fs::path& out, const Notify& update);
}
