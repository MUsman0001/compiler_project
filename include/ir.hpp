#pragma once

#include "ast.hpp"

#include <ostream>
#include <string>
#include <vector>

namespace mini {

struct TacInstr {
    std::string result;
    std::string op;
    std::string arg1;
    std::string arg2;
    std::string jumpLabel;  // for goto / label lines

    static TacInstr assign(const std::string& r, const std::string& a);
    static TacInstr bin(const std::string& r, const std::string& op,
                        const std::string& a1, const std::string& a2);
    static TacInstr unary(const std::string& r, const std::string& op, const std::string& a);
    static TacInstr copy(const std::string& r, const std::string& a);
    static TacInstr goTo(const std::string& target);
    static TacInstr ifFalse(const std::string& cond, const std::string& target);
    static TacInstr makeLabel(const std::string& name);
    static TacInstr print(const std::string& a);

    std::string toString() const;
};

class IRGenerator {
public:
    std::vector<TacInstr> generate(const Program& program);
    void write(std::ostream& out) const;
    const std::vector<TacInstr>& instructions() const { return code_; }

private:
    std::vector<TacInstr> code_;
    int tempCount_ = 0;
    int labelCount_ = 0;

    std::string freshTemp();
    std::string freshLabel();
    void emit(TacInstr instr);
    void emitLabel(const std::string& name);

    void genProgram(const Program& program);
    void genStmt(const Stmt& stmt);
    std::string genExpr(const Expr& expr);
    std::string genExprInto(const Expr& expr, const std::string& target);
};

}  // namespace mini
