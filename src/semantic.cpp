#include "tinyc/semantic.h"

namespace tinyc {

bool SemanticAnalyzer::analyze(const Program& program, std::vector<std::string>& errors) {
    declared_.clear();

    for (const auto& stmt : program.statements) {
        analyzeStatement(stmt.get(), errors);
    }

    return errors.empty();
}

void SemanticAnalyzer::analyzeStatement(const Stmt* stmt, std::vector<std::string>& errors) {
    if (const auto* letStmt = dynamic_cast<const LetStmt*>(stmt)) {
        analyzeLet(letStmt, errors);
        return;
    }

    if (const auto* assignStmt = dynamic_cast<const AssignStmt*>(stmt)) {
        analyzeAssign(assignStmt, errors);
        return;
    }

    if (const auto* printStmt = dynamic_cast<const PrintStmt*>(stmt)) {
        inferExpressionType(printStmt->value.get(), errors);
        return;
    }

    if (const auto* forStmt = dynamic_cast<const ForStmt*>(stmt)) {
        analyzeStatement(forStmt->initializer.get(), errors);
        const ExprType conditionType = inferExpressionType(forStmt->condition.get(), errors);
        if (conditionType != ExprType::Number) {
            errors.push_back("ghuro condition must be a number expression.");
        }
        analyzeStatement(forStmt->increment.get(), errors);
        analyzeStatement(forStmt->body.get(), errors);
        return;
    }

    if (const auto* ifStmt = dynamic_cast<const IfStmt*>(stmt)) {
        const ExprType conditionType = inferExpressionType(ifStmt->condition.get(), errors);
        if (conditionType != ExprType::Number) {
            errors.push_back("jodi condition must be a number expression.");
        }
        analyzeStatement(ifStmt->body.get(), errors);
        if (ifStmt->elseBranch != nullptr) {
            analyzeStatement(ifStmt->elseBranch.get(), errors);
        }
        return;
    }
}

void SemanticAnalyzer::analyzeLet(const LetStmt* stmt, std::vector<std::string>& errors) {
    if (declared_.find(stmt->name) != declared_.end()) {
        errors.push_back("Variable '" + stmt->name + "' already declared.");
    }
    declared_[stmt->name] = inferExpressionType(stmt->initializer.get(), errors);
}

void SemanticAnalyzer::analyzeAssign(const AssignStmt* stmt, std::vector<std::string>& errors) {
    const auto it = declared_.find(stmt->name);
    if (it == declared_.end()) {
        errors.push_back("Cannot assign to undeclared variable '" + stmt->name + "'.");
        inferExpressionType(stmt->value.get(), errors);
        return;
    }

    const ExprType valueType = inferExpressionType(stmt->value.get(), errors);
    if (valueType != it->second) {
        errors.push_back("Type mismatch in assignment to '" + stmt->name + "'.");
    }
}

ExprType SemanticAnalyzer::inferExpressionType(const Expr* expr, std::vector<std::string>& errors) {
    if (dynamic_cast<const NumberExpr*>(expr) != nullptr) {
        return ExprType::Number;
    }

    if (dynamic_cast<const StringExpr*>(expr) != nullptr) {
        return ExprType::String;
    }

    if (const auto* var = dynamic_cast<const VariableExpr*>(expr)) {
        const auto it = declared_.find(var->name);
        if (it == declared_.end()) {
            errors.push_back("Use of undeclared variable '" + var->name + "'.");
            return ExprType::Number;
        }
        return it->second;
    }

    if (const auto* unary = dynamic_cast<const UnaryExpr*>(expr)) {
        const ExprType operandType = inferExpressionType(unary->operand.get(), errors);
        if (operandType != ExprType::Number) {
            errors.push_back("Unary '-' expects a number expression.");
        }
        return ExprType::Number;
    }

    if (const auto* binary = dynamic_cast<const BinaryExpr*>(expr)) {
        const ExprType leftType = inferExpressionType(binary->left.get(), errors);
        const ExprType rightType = inferExpressionType(binary->right.get(), errors);
        if (leftType != ExprType::Number || rightType != ExprType::Number) {
            errors.push_back("Binary operator '" + binary->op + "' expects number operands.");
        }
        return ExprType::Number;
    }

    if (const auto* call = dynamic_cast<const CallExpr*>(expr)) {
        for (const auto& arg : call->args) {
            inferExpressionType(arg.get(), errors);
        }

        if (call->name == "naw") {
            if (!call->args.empty()) {
                errors.push_back("naw() takes no arguments.");
            }
            return ExprType::Number;
        }

        errors.push_back("Unknown function '" + call->name + "'.");
        return ExprType::Number;
    }

    return ExprType::Number;
}

} // namespace tinyc
