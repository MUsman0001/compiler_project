#pragma once

#include "html_report.hpp"

#include <string>

namespace mini {

CompileSnapshot runCompilePipeline(const std::string& sourcePath, const std::string& sourceText);

}  // namespace mini
