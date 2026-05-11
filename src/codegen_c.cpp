#include "tinyc/codegen_c.h"

#include <unordered_map>
#include <sstream>
#include <stdexcept>

namespace tinyc {

std::string CCodeGenerator::generate(const Program& program) {
    std::ostringstream out;
    std::unordered_map<std::string, ExprType> symbols;

    out << "#include <stdio.h>\n";
    out << "#include <string.h>\n\n";
    out << "static char tinyc_concat_buf[65536];\n\n";
    out << "static long tinyc_naw_input(void) {\n";
    out << "    long value = 0;\n";
    out << "    if (scanf(\"%ld\", &value) != 1) {\n";
    out << "        return 0;\n";
    out << "    }\n";
    out << "    return value;\n";
    out << "}\n\n";
    out << "int main(void) {\n";

    for (const auto& stmt : program.statements) {
        emitStatement(out, stmt.get(), symbols, 1);
    }

    out << "    return 0;\n";
    out << "}\n";
    return out.str();
}

void CCodeGenerator::emitStatement(std::ostringstream& out,
                                   const Stmt* stmt,
                                   std::unordered_map<std::string, ExprType>& symbols,
                                   int indentLevel) {
    const std::string indent = makeIndent(indentLevel);

    if (const auto* letStmt = dynamic_cast<const LetStmt*>(stmt)) {
        const ExprType type = inferExprType(letStmt->initializer.get(), symbols);
        symbols[letStmt->name] = type;
        if (type == ExprType::String) {
            out << indent << "const char* " << letStmt->name << " = " << emitExpr(letStmt->initializer.get(), symbols) << ";\n";
        } else {
            out << indent << "long " << letStmt->name << " = " << emitExpr(letStmt->initializer.get(), symbols) << ";\n";
        }
        return;
    }

    if (const auto* assignStmt = dynamic_cast<const AssignStmt*>(stmt)) {
        out << indent << assignStmt->name << " = " << emitExpr(assignStmt->value.get(), symbols) << ";\n";
        return;
    }

    if (const auto* printStmt = dynamic_cast<const PrintStmt*>(stmt)) {
        const ExprType type = inferExprType(printStmt->value.get(), symbols);
        if (type == ExprType::String) {
            out << indent << "printf(\"%s\\n\", " << emitExpr(printStmt->value.get(), symbols) << ");\n";
        } else {
            out << indent << "printf(\"%ld\\n\", (long)(" << emitExpr(printStmt->value.get(), symbols) << "));\n";
        }
        return;
    }

    if (const auto* printNoNewlineStmt = dynamic_cast<const PrintNoNewlineStmt*>(stmt)) {
        const ExprType type = inferExprType(printNoNewlineStmt->value.get(), symbols);
        if (type == ExprType::String) {
            out << indent << "printf(\"%s\", " << emitExpr(printNoNewlineStmt->value.get(), symbols) << ");\n";
        } else {
            out << indent << "printf(\"%ld\", (long)(" << emitExpr(printNoNewlineStmt->value.get(), symbols) << "));\n";
        }
        return;
    }

    if (const auto* forStmt = dynamic_cast<const ForStmt*>(stmt)) {
        std::string initCode;
        if (const auto* initLet = dynamic_cast<const LetStmt*>(forStmt->initializer.get())) {
            const ExprType type = inferExprType(initLet->initializer.get(), symbols);
            symbols[initLet->name] = type;
            if (type == ExprType::String) {
                throw std::runtime_error("ghuro initializer variable must be numeric.");
            }
            initCode = "long " + initLet->name + " = " + emitExpr(initLet->initializer.get(), symbols);
        } else if (const auto* initAssign = dynamic_cast<const AssignStmt*>(forStmt->initializer.get())) {
            const auto it = symbols.find(initAssign->name);
            if (it == symbols.end()) {
                throw std::runtime_error("Unknown variable in ghuro initializer: " + initAssign->name);
            }
            if (it->second != ExprType::Number) {
                throw std::runtime_error("ghuro initializer variable must be numeric.");
            }
            initCode = initAssign->name + " = " + emitExpr(initAssign->value.get(), symbols);
        } else {
            throw std::runtime_error("Unsupported ghuro initializer statement.");
        }

        const ExprType conditionType = inferExprType(forStmt->condition.get(), symbols);
        if (conditionType != ExprType::Number) {
            throw std::runtime_error("ghuro condition must be numeric.");
        }

        std::string incrementCode;
        if (const auto* incAssign = dynamic_cast<const AssignStmt*>(forStmt->increment.get())) {
            const auto it = symbols.find(incAssign->name);
            if (it == symbols.end()) {
                throw std::runtime_error("Unknown variable in ghuro increment: " + incAssign->name);
            }
            if (it->second != ExprType::Number) {
                throw std::runtime_error("ghuro increment variable must be numeric.");
            }
            incrementCode = incAssign->name + " = " + emitExpr(incAssign->value.get(), symbols);
        } else {
            throw std::runtime_error("ghuro increment must be an assignment.");
        }

        out << indent << "for (" << initCode << "; " << emitExpr(forStmt->condition.get(), symbols) << "; "
            << incrementCode << ") {\n";
        emitStatement(out, forStmt->body.get(), symbols, indentLevel + 1);
        out << indent << "}\n";
        return;
    }

    if (const auto* ifStmt = dynamic_cast<const IfStmt*>(stmt)) {
        const ExprType conditionType = inferExprType(ifStmt->condition.get(), symbols);
        if (conditionType != ExprType::Number) {
            throw std::runtime_error("jodi condition must be numeric.");
        }

        out << indent << "if (" << emitExpr(ifStmt->condition.get(), symbols) << ") {\n";
        emitStatement(out, ifStmt->body.get(), symbols, indentLevel + 1);
        out << indent << "}\n";

        if (ifStmt->elseBranch != nullptr) {
            if (dynamic_cast<const IfStmt*>(ifStmt->elseBranch.get()) != nullptr) {
                out << indent << "else ";
                emitStatement(out, ifStmt->elseBranch.get(), symbols, indentLevel);
            } else {
                out << indent << "else {\n";
                emitStatement(out, ifStmt->elseBranch.get(), symbols, indentLevel + 1);
                out << indent << "}\n";
            }
        }
        return;
    }

    if (const auto* blockStmt = dynamic_cast<const BlockStmt*>(stmt)) {
        for (const auto& s : blockStmt->statements) {
            emitStatement(out, s.get(), symbols, indentLevel);
        }
        return;
    }

    throw std::runtime_error("Unsupported statement in code generator.");
}

std::string CCodeGenerator::makeIndent(int indentLevel) const {
    return std::string(static_cast<std::size_t>(indentLevel) * 4, ' ');
}

std::string CCodeGenerator::emitExpr(const Expr* expr, const std::unordered_map<std::string, ExprType>& symbols) {
    if (const auto* number = dynamic_cast<const NumberExpr*>(expr)) {
        return std::to_string(number->value);
    }

    if (const auto* str = dynamic_cast<const StringExpr*>(expr)) {
        return "\"" + escapeCString(str->value) + "\"";
    }

    if (const auto* var = dynamic_cast<const VariableExpr*>(expr)) {
        return var->name;
    }

    if (const auto* unary = dynamic_cast<const UnaryExpr*>(expr)) {
        return std::string("(") + unary->op + emitExpr(unary->operand.get(), symbols) + ")";
    }

    if (const auto* binary = dynamic_cast<const BinaryExpr*>(expr)) {
        // Handle string concatenation with +
        if (binary->op == "+") {
            const ExprType leftType = inferExprType(binary->left.get(), symbols);
            const ExprType rightType = inferExprType(binary->right.get(), symbols);
            
            if (leftType == ExprType::String || rightType == ExprType::String) {
                // String concatenation - use sprintf
                return "(sprintf(tinyc_concat_buf, \"%s%s\", " + emitExpr(binary->left.get(), symbols) + ", " +
                       emitExpr(binary->right.get(), symbols) + "), tinyc_concat_buf)";
            }
        }
        return "(" + emitExpr(binary->left.get(), symbols) + " " + binary->op + " " +
               emitExpr(binary->right.get(), symbols) + ")";
    }

    if (const auto* call = dynamic_cast<const CallExpr*>(expr)) {
        if (call->name == "naw") {
            return "tinyc_naw_input()";
        }
        throw std::runtime_error("Unsupported function in code generator: " + call->name);
    }

    throw std::runtime_error("Unsupported expression node in code generator.");
}

std::string CCodeGenerator::escapeCString(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());

    for (char c : value) {
        switch (c) {
        case '\\': escaped += "\\\\"; break;
        case '"': escaped += "\\\""; break;
        case '\n': escaped += "\\n"; break;
        case '\t': escaped += "\\t"; break;
        case '\r': escaped += "\\r"; break;
        default: escaped.push_back(c); break;
        }
    }

    return escaped;
}

ExprType CCodeGenerator::inferExprType(const Expr* expr, const std::unordered_map<std::string, ExprType>& symbols) {
    if (dynamic_cast<const NumberExpr*>(expr) != nullptr) {
        return ExprType::Number;
    }

    if (dynamic_cast<const StringExpr*>(expr) != nullptr) {
        return ExprType::String;
    }

    if (const auto* var = dynamic_cast<const VariableExpr*>(expr)) {
        const auto it = symbols.find(var->name);
        if (it == symbols.end()) {
            throw std::runtime_error("Unknown variable in code generation: " + var->name);
        }
        return it->second;
    }

    if (dynamic_cast<const UnaryExpr*>(expr) != nullptr || dynamic_cast<const BinaryExpr*>(expr) != nullptr) {
        return ExprType::Number;
    }

    if (const auto* call = dynamic_cast<const CallExpr*>(expr)) {
        if (call->name == "naw") {
            return ExprType::Number;
        }
        throw std::runtime_error("Unknown function in code generation: " + call->name);
    }

    throw std::runtime_error("Unsupported expression node for type inference in code generator.");
}

} // namespace tinyc
