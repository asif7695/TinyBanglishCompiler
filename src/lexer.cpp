#include "tinyc/lexer.h"

#include <cctype>
#include <stdexcept>

namespace tinyc {

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (!isAtEnd()) {
        tokens.push_back(nextToken());
    }
    tokens.push_back(makeToken(TokenType::End, line_, column_, ""));
    return tokens;
}

Token Lexer::nextToken() {
    skipWhitespace();
    if (isAtEnd()) {
        return makeToken(TokenType::End, line_, column_, "");
    }

    const int startLine = line_;
    const int startColumn = column_;
    const char c = advance();

    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        index_--;
        column_--;
        return identifierOrKeyword(startLine, startColumn);
    }

    if (std::isdigit(static_cast<unsigned char>(c))) {
        index_--;
        column_--;
        return number(startLine, startColumn);
    }

    if (c == '"') {
        return stringLiteral(startLine, startColumn);
    }

    switch (c) {
    case '=':
        if (match('=')) {
            return makeToken(TokenType::EqualEqual, startLine, startColumn, "==");
        }
        return makeToken(TokenType::Equal, startLine, startColumn, "=");
    case '!':
        if (match('=')) {
            return makeToken(TokenType::BangEqual, startLine, startColumn, "!=");
        }
        throw std::runtime_error("Unexpected character '!' at " + std::to_string(startLine) + ":" +
                                 std::to_string(startColumn));
    case '>': return makeToken(TokenType::Greater, startLine, startColumn, ">");
    case '<': return makeToken(TokenType::Less, startLine, startColumn, "<");
    case '&':
        if (match('&')) {
            return makeToken(TokenType::AndAnd, startLine, startColumn, "&&");
        }
        throw std::runtime_error("Unexpected character '&' at " + std::to_string(startLine) + ":" +
                                 std::to_string(startColumn));
    case '|':
        if (match('|')) {
            return makeToken(TokenType::OrOr, startLine, startColumn, "||");
        }
        throw std::runtime_error("Unexpected character '|' at " + std::to_string(startLine) + ":" +
                                 std::to_string(startColumn));
    case ';': return makeToken(TokenType::Semicolon, startLine, startColumn, ";");
    case '(': return makeToken(TokenType::LParen, startLine, startColumn, "(");
    case ')': return makeToken(TokenType::RParen, startLine, startColumn, ")");
    case '{': return makeToken(TokenType::LBrace, startLine, startColumn, "{");
    case '}': return makeToken(TokenType::RBrace, startLine, startColumn, "}");
    case '+': return makeToken(TokenType::Plus, startLine, startColumn, "+");
    case '-': return makeToken(TokenType::Minus, startLine, startColumn, "-");
    case '*': return makeToken(TokenType::Star, startLine, startColumn, "*");
    case '/': return makeToken(TokenType::Slash, startLine, startColumn, "/");
    default:
        throw std::runtime_error("Unexpected character '" + std::string(1, c) +
                                 "' at " + std::to_string(startLine) + ":" + std::to_string(startColumn));
    }
}

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        const char c = peek();
        if (c == ' ' || c == '\r' || c == '\t') {
            advance();
            continue;
        }
        if (c == '#') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
            continue;
        }
        if (c == '\n') {
            advance();
            continue;
        }
        break;
    }
}

bool Lexer::isAtEnd() const {
    return index_ >= source_.size();
}

char Lexer::peek() const {
    if (isAtEnd()) {
        return '\0';
    }
    return source_[index_];
}

char Lexer::advance() {
    const char c = source_[index_++];
    if (c == '\n') {
        line_++;
        column_ = 1;
    } else {
        column_++;
    }
    return c;
}

bool Lexer::match(char expected) {
    if (isAtEnd() || source_[index_] != expected) {
        return false;
    }
    advance();
    return true;
}

Token Lexer::makeToken(TokenType type, int startLine, int startColumn, std::string lexeme) const {
    return Token{type, std::move(lexeme), startLine, startColumn};
}

Token Lexer::identifierOrKeyword(int startLine, int startColumn) {
    std::string text;
    while (!isAtEnd() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
        text.push_back(advance());
    }

    if (text == "dhoro") {
        return makeToken(TokenType::Let, startLine, startColumn, text);
    }
    if (text == "dekhao") {
        return makeToken(TokenType::Print, startLine, startColumn, text);
    }
    if (text == "ghoshao") {
        return makeToken(TokenType::PrintNoNewline, startLine, startColumn, text);
    }
    if (text == "ghuro") {
        return makeToken(TokenType::For, startLine, startColumn, text);
    }
    if (text == "jodi") {
        return makeToken(TokenType::If, startLine, startColumn, text);
    }
    if (text == "jodinahoy") {
        return makeToken(TokenType::ElseIf, startLine, startColumn, text);
    }
    if (text == "nahoy") {
        return makeToken(TokenType::Else, startLine, startColumn, text);
    }
    if (text == "choto") {
        return makeToken(TokenType::Less, startLine, startColumn, "<");
    }
    if (text == "boro") {
        return makeToken(TokenType::Greater, startLine, startColumn, ">");
    }
    if (text == "shoman") {
        return makeToken(TokenType::EqualEqual, startLine, startColumn, "==");
    }
    if (text == "shomana") {
        return makeToken(TokenType::BangEqual, startLine, startColumn, "!=");
    }
    if (text == "boshmi") {
        return makeToken(TokenType::BangEqual, startLine, startColumn, "!=");
    }
    if (text == "ebong") {
        return makeToken(TokenType::AndAnd, startLine, startColumn, "&&");
    }
    if (text == "othoba") {
        return makeToken(TokenType::OrOr, startLine, startColumn, "||");
    }
    return makeToken(TokenType::Identifier, startLine, startColumn, text);
}

Token Lexer::number(int startLine, int startColumn) {
    std::string text;
    while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
        text.push_back(advance());
    }
    return makeToken(TokenType::Number, startLine, startColumn, text);
}

Token Lexer::stringLiteral(int startLine, int startColumn) {
    std::string value;

    while (!isAtEnd()) {
        const char c = advance();
        if (c == '"') {
            return makeToken(TokenType::String, startLine, startColumn, value);
        }

        if (c == '\\') {
            if (isAtEnd()) {
                break;
            }

            const char escaped = advance();
            switch (escaped) {
            case 'n': value.push_back('\n'); break;
            case 't': value.push_back('\t'); break;
            case 'r': value.push_back('\r'); break;
            case '"': value.push_back('"'); break;
            case '\\': value.push_back('\\'); break;
            default: value.push_back(escaped); break;
            }
            continue;
        }

        value.push_back(c);
    }

    throw std::runtime_error("Unterminated string literal at " + std::to_string(startLine) + ":" +
                             std::to_string(startColumn));
}

} // namespace tinyc
