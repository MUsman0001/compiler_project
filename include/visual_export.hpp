#pragma once

#include "ast.hpp"
#include "first_follow.hpp"
#include "ir.hpp"
#include "symbol_table.hpp"
#include "token.hpp"

#include <sstream>
#include <string>
#include <vector>

namespace mini {

std::string buildMermaidAst(const Program& program);
std::string buildMermaidCfg(const std::vector<TacInstr>& ir);
std::string buildFirstFollowHtml();
std::string buildTokenChipsHtml(const std::vector<Token>& tokens);

}  // namespace mini
