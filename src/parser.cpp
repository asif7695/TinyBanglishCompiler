#include "tinyc/parser.h"

#include <memory>

namespace tinyc {

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

Program Parser::parseProgram() {
    Program program;
    while (!isAtEnd()) {
        program.statements.push_back(parseStatement());
    }
    return program;
}

std::unique_ptr<Stmt> Parser::parseStatement() {
    if (match(TokenType::Let)) {
        return parseLetStatement();
    }
    if (match(TokenType::Print)) {
        return parsePrintStatement();
    }
    if (match(TokenType::PrintNoNewline)) {
        return parsePrintNoNewlineStatement();
    }
    if (match(TokenType::For)) {
        return parseForStatement();
    }
    if (match(TokenType::If)) {
        return parseIfStatement();
    }
    if (match(TokenType::LBrace)) {
        return parseBlockStatement();
    }
    if (peek().type == TokenType::Identifier) {
        return parseAssignmentStatement();
    }

    const Token& token = peek();
    throw ParseError("Unexpected token '" + token.lexeme + "' at " + std::to_string(token.line) +
                     ":" + std::to_string(token.column));
}

std::unique_ptr<Stmt> Parser::parseBlockStatement() {
    auto block = std::make_unique<BlockStmt>();
    
    while (!isAtEnd() && peek().type != TokenType::RBrace) {
        block->statements.push_back(parseStatement());
    }
    
    consume(TokenType::RBrace, "Expected '}' to close block.");
    return block;
}

std::unique_ptr<Stmt> Parser::parseLetStatement() {
    const Token& name = consume(TokenType::Identifier, "Expected variable name after 'dhoro'.");
    consume(TokenType::Equal, "Expected '=' after variable name.");
    std::unique_ptr<Expr> initializer = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after dhoro declaration.");

    auto stmt = std::make_unique<LetStmt>();
    stmt->name = name.lexeme;
    stmt->initializer = std::move(initializer);
    return stmt;
}

std::unique_ptr<Stmt> Parser::parsePrintStatement() {
    std::unique_ptr<Expr> value = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after dekhao statement.");

    auto stmt = std::make_unique<PrintStmt>();
    stmt->value = std::move(value);
    return stmt;
}

std::unique_ptr<Stmt> Parser::parsePrintNoNewlineStatement() {
    std::unique_ptr<Expr> value = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after ghoshao statement.");

    auto stmt = std::make_unique<PrintNoNewlineStmt>();
    stmt->value = std::move(value);
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseAssignmentStatement() {
    const Token& name = consume(TokenType::Identifier, "Expected variable name.");
    consume(TokenType::Equal, "Expected '=' in assignment.");
    std::unique_ptr<Expr> value = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after assignment.");

    auto stmt = std::make_unique<AssignStmt>();
    stmt->name = name.lexeme;
    stmt->value = std::move(value);
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseForStatement() {
    consume(TokenType::LParen, "Expected '(' after 'ghuro'.");

    std::unique_ptr<Stmt> initializer;
    if (match(TokenType::Let)) {
        initializer = parseHeaderLetStatement();
    } else {
        initializer = parseHeaderAssignmentStatement();
    }

    consume(TokenType::Semicolon, "Expected ';' after ghuro initializer.");
    std::unique_ptr<Expr> condition = parseExpression();
    consume(TokenType::Semicolon, "Expected ';' after ghuro condition.");
    std::unique_ptr<Stmt> increment = parseHeaderAssignmentStatement();
    consume(TokenType::RParen, "Expected ')' after ghuro header.");

    std::unique_ptr<Stmt> body = parseStatement();

    auto stmt = std::make_unique<ForStmt>();
    stmt->initializer = std::move(initializer);
    stmt->condition = std::move(condition);
    stmt->increment = std::move(increment);
    stmt->body = std::move(body);
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseIfStatement() {
    consume(TokenType::LParen, "Expected '(' after 'jodi'.");
    std::unique_ptr<Expr> condition = parseExpression();
    consume(TokenType::RParen, "Expected ')' after jodi condition.");

    std::unique_ptr<Stmt> body = parseStatement();

    auto stmt = std::make_unique<IfStmt>();
    stmt->condition = std::move(condition);
    stmt->body = std::move(body);
    stmt->elseBranch = parseIfTail();
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseIfTail() {
    if (match(TokenType::ElseIf)) {
        consume(TokenType::LParen, "Expected '(' after 'jodinahoy'.");
        std::unique_ptr<Expr> condition = parseExpression();
        consume(TokenType::RParen, "Expected ')' after jodinahoy condition.");

        std::unique_ptr<Stmt> body = parseStatement();

        auto elseIfStmt = std::make_unique<IfStmt>();
        elseIfStmt->condition = std::move(condition);
        elseIfStmt->body = std::move(body);
        elseIfStmt->elseBranch = parseIfTail();
        return elseIfStmt;
    }

    if (match(TokenType::Else)) {
        return parseStatement();
    }

    return nullptr;
}

std::unique_ptr<Stmt> Parser::parseHeaderLetStatement() {
    const Token& name = consume(TokenType::Identifier, "Expected variable name after 'dhoro'.");
    consume(TokenType::Equal, "Expected '=' after variable name.");
    std::unique_ptr<Expr> initializer = parseExpression();

    auto stmt = std::make_unique<LetStmt>();
    stmt->name = name.lexeme;
    stmt->initializer = std::move(initializer);
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseHeaderAssignmentStatement() {
    const Token& name = consume(TokenType::Identifier, "Expected variable name.");
    consume(TokenType::Equal, "Expected '=' in assignment.");
    std::unique_ptr<Expr> value = parseExpression();

    auto stmt = std::make_unique<AssignStmt>();
    stmt->name = name.lexeme;
    stmt->value = std::move(value);
    return stmt;
}

std::unique_ptr<Expr> Parser::parseExpression() {
    return parseLogicalOr();
}

std::unique_ptr<Expr> Parser::parseLogicalOr() {
    std::unique_ptr<Expr> expr = parseLogicalAnd();

    while (match(TokenType::OrOr)) {
        const std::string op = previous().lexeme;
        std::unique_ptr<Expr> right = parseLogicalAnd();

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::parseLogicalAnd() {
    std::unique_ptr<Expr> expr = parseEquality();

    while (match(TokenType::AndAnd)) {
        const std::string op = previous().lexeme;
        std::unique_ptr<Expr> right = parseEquality();

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::parseEquality() {
    std::unique_ptr<Expr> expr = parseComparison();

    while (match(TokenType::EqualEqual) || match(TokenType::BangEqual)) {
        const std::string op = previous().lexeme;
        std::unique_ptr<Expr> right = parseComparison();

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::parseComparison() {
    std::unique_ptr<Expr> expr = parseTerm();

    while (match(TokenType::Greater) || match(TokenType::Less)) {
        const std::string op = previous().lexeme;
        std::unique_ptr<Expr> right = parseTerm();

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::parseTerm() {
    std::unique_ptr<Expr> expr = parseFactor();

    while (match(TokenType::Plus) || match(TokenType::Minus)) {
        const std::string op = previous().lexeme;
        std::unique_ptr<Expr> right = parseFactor();

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::parseFactor() {
    std::unique_ptr<Expr> expr = parseUnary();

    while (match(TokenType::Star) || match(TokenType::Slash)) {
        const std::string op = previous().lexeme;
        std::unique_ptr<Expr> right = parseUnary();

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op;
        binary->left = std::move(expr);
        binary->right = std::move(right);
        expr = std::move(binary);
    }

    return expr;
}

std::unique_ptr<Expr> Parser::parseUnary() {
    if (match(TokenType::Minus)) {
        auto unary = std::make_unique<UnaryExpr>();
        unary->op = '-';
        unary->operand = parseUnary();
        return unary;
    }
    return parsePrimary();
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    if (match(TokenType::Number)) {
        auto number = std::make_unique<NumberExpr>();
        number->value = std::stol(previous().lexeme);
        return number;
    }

    if (match(TokenType::String)) {
        auto stringExpr = std::make_unique<StringExpr>();
        stringExpr->value = previous().lexeme;
        return stringExpr;
    }

    if (match(TokenType::Identifier)) {
        const std::string identifier = previous().lexeme;
        if (match(TokenType::LParen)) {
            auto call = std::make_unique<CallExpr>();
            call->name = identifier;
            if (peek().type != TokenType::RParen) {
                call->args.push_back(parseExpression());
            }
            consume(TokenType::RParen, "Expected ')' after function call.");
            return call;
        }

        auto var = std::make_unique<VariableExpr>();
        var->name = identifier;
        return var;
    }

    if (match(TokenType::LParen)) {
        std::unique_ptr<Expr> expr = parseExpression();
        consume(TokenType::RParen, "Expected ')' after expression.");
        return expr;
    }

    const Token& token = peek();
    throw ParseError("Expected expression at " + std::to_string(token.line) + ":" + std::to_string(token.column));
}

bool Parser::match(TokenType type) {
    if (peek().type != type) {
        return false;
    }
    current_++;
    return true;
}

const Token& Parser::consume(TokenType type, const std::string& message) {
    if (peek().type == type) {
        return tokens_[current_++];
    }
    const Token& token = peek();
    throw ParseError(message + " Found '" + token.lexeme + "' at " + std::to_string(token.line) +
                     ":" + std::to_string(token.column));
}

const Token& Parser::peek() const {
    return tokens_[current_];
}

const Token& Parser::previous() const {
    return tokens_[current_ - 1];
}

bool Parser::isAtEnd() const {
    return peek().type == TokenType::End;
}

} // namespace tinyc
