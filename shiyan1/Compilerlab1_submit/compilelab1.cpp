#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

enum class TokenType {
    Identifier,
    Number,
    KeywordInt,
    KeywordReturn,
    LParen,
    RParen,
    LBrace,
    RBrace,
    Semicolon,
    Comma,
    Assign,
    Operator,
    End
};

struct Token {
    TokenType type;
    string text;
};

class Lexer {
public:
    explicit Lexer(const string &source) : source_(source) {}

    vector<Token> tokenize() {
        vector<Token> tokens;
        while (pos_ < source_.size()) {
            char ch = source_[pos_];
            if (isspace(static_cast<unsigned char>(ch))) {
                ++pos_;
            } else if (isIdentifierStart(ch)) {
                tokens.push_back(readIdentifier());
            } else if (isdigit(static_cast<unsigned char>(ch))) {
                tokens.push_back(readNumber());
            } else {
                tokens.push_back(readSymbol());
            }
        }
        tokens.push_back({TokenType::End, ""});
        return tokens;
    }

private:
    bool isIdentifierStart(char ch) const {
        return isalpha(static_cast<unsigned char>(ch)) || ch == '_';
    }

    bool isIdentifierPart(char ch) const {
        return isalnum(static_cast<unsigned char>(ch)) || ch == '_';
    }

    Token readIdentifier() {
        size_t start = pos_;
        while (pos_ < source_.size() && isIdentifierPart(source_[pos_])) {
            ++pos_;
        }
        string text = source_.substr(start, pos_ - start);
        if (text == "int") {
            return {TokenType::KeywordInt, text};
        }
        if (text == "return") {
            return {TokenType::KeywordReturn, text};
        }
        return {TokenType::Identifier, text};
    }

    Token readNumber() {
        size_t start = pos_;
        while (pos_ < source_.size() && isdigit(static_cast<unsigned char>(source_[pos_]))) {
            ++pos_;
        }
        return {TokenType::Number, source_.substr(start, pos_ - start)};
    }

    Token readSymbol() {
        if (pos_ + 1 < source_.size()) {
            string two = source_.substr(pos_, 2);
            if (two == "<=" || two == ">=" || two == "==" || two == "!=" ||
                two == "&&" || two == "||") {
                pos_ += 2;
                return {TokenType::Operator, two};
            }
        }

        char ch = source_[pos_++];
        switch (ch) {
        case '(':
            return {TokenType::LParen, "("};
        case ')':
            return {TokenType::RParen, ")"};
        case '{':
            return {TokenType::LBrace, "{"};
        case '}':
            return {TokenType::RBrace, "}"};
        case ';':
            return {TokenType::Semicolon, ";"};
        case ',':
            return {TokenType::Comma, ","};
        case '=':
            return {TokenType::Assign, "="};
        case '+':
        case '-':
        case '*':
        case '/':
        case '%':
        case '<':
        case '>':
        case '&':
        case '|':
        case '^':
            return {TokenType::Operator, string(1, ch)};
        default:
            throw runtime_error("unexpected character: " + string(1, ch));
        }
    }

    string source_;
    size_t pos_ = 0;
};

class Parser {
public:
    explicit Parser(vector<Token> tokens) : tokens_(tokens) {}

    void parse() {
        emitPreamble();
        expect(TokenType::KeywordInt);
        expectIdentifier("main");
        expect(TokenType::LParen);
        if (match(TokenType::KeywordInt)) {
            string firstParam = expectIdentifier();
            variables_[firstParam] = -8;
            int paramOffset = 12;
            while (match(TokenType::Comma)) {
                expect(TokenType::KeywordInt);
                string param = expectIdentifier();
                variables_[param] = -paramOffset;
                paramOffset += 4;
            }
        }
        expect(TokenType::RParen);
        expect(TokenType::LBrace);

        while (!check(TokenType::RBrace) && !check(TokenType::End)) {
            parseStatement();
        }
        expect(TokenType::RBrace);
        if (!returned_) {
            out_ << "mov eax, 0\n";
            emitEpilogue();
        }
    }

private:
    void parseStatement() {
        if (match(TokenType::KeywordInt)) {
            parseDeclaration();
        } else if (match(TokenType::KeywordReturn)) {
            parseReturn();
        } else if (check(TokenType::Identifier) && peek().text == "println_int") {
            parsePrintln();
        } else if (check(TokenType::Identifier)) {
            parseAssignment();
        } else {
            throw runtime_error("unexpected token in statement: " + peek().text);
        }
    }

    void parseDeclaration() {
        string name = expectIdentifier();
        expect(TokenType::Semicolon);
        if (!variables_.count(name)) {
            variables_[name] = nextOffset();
        }
        out_ << "mov DWORD PTR " << addressOf(name) << ", 0\n";
    }

    void parseAssignment() {
        string name = expectIdentifier();
        expect(TokenType::Assign);
        parseExpression();
        expect(TokenType::Semicolon);
        out_ << "mov DWORD PTR " << addressOf(name) << ", eax\n";
    }

    void parseReturn() {
        parseExpression();
        expect(TokenType::Semicolon);
        emitEpilogue();
        returned_ = true;
    }

    void parsePrintln() {
        expectIdentifier("println_int");
        expect(TokenType::LParen);
        parseExpression();
        expect(TokenType::RParen);
        expect(TokenType::Semicolon);
        out_ << "push eax\n";
        out_ << "push offset format_str\n";
        out_ << "call printf\n";
        out_ << "add esp, 8\n";
    }

    void parseExpression() {
        parseLogicalOr();
    }

    void parseLogicalOr() {
        parseLogicalAnd();
        while (matchOperator("||")) {
            emitPushEax();
            parseLogicalAnd();
            emitPopEcx();
            out_ << "or eax, ecx\n";
            out_ << "setne al\n";
            out_ << "movzx eax, al\n";
        }
    }

    void parseLogicalAnd() {
        parseBitOr();
        while (matchOperator("&&")) {
            emitPushEax();
            parseBitOr();
            emitPopEcx();
            out_ << "test ecx, ecx\n";
            out_ << "setne cl\n";
            out_ << "test eax, eax\n";
            out_ << "setne al\n";
            out_ << "and al, cl\n";
            out_ << "movzx eax, al\n";
        }
    }

    void parseBitOr() {
        parseBitXor();
        while (matchOperator("|")) {
            emitPushEax();
            parseBitXor();
            emitPopEcx();
            out_ << "or eax, ecx\n";
        }
    }

    void parseBitXor() {
        parseBitAnd();
        while (matchOperator("^")) {
            emitPushEax();
            parseBitAnd();
            emitPopEcx();
            out_ << "xor eax, ecx\n";
        }
    }

    void parseBitAnd() {
        parseEquality();
        while (matchOperator("&")) {
            emitPushEax();
            parseEquality();
            emitPopEcx();
            out_ << "and eax, ecx\n";
        }
    }

    void parseEquality() {
        parseRelational();
        while (checkOperator("==") || checkOperator("!=")) {
            string op = advance().text;
            emitPushEax();
            parseRelational();
            emitComparison(op);
        }
    }

    void parseRelational() {
        parseAdditive();
        while (checkOperator("<") || checkOperator("<=") || checkOperator(">") || checkOperator(">=")) {
            string op = advance().text;
            emitPushEax();
            parseAdditive();
            emitComparison(op);
        }
    }

    void parseAdditive() {
        parseMultiplicative();
        while (checkOperator("+") || checkOperator("-")) {
            string op = advance().text;
            emitPushEax();
            parseMultiplicative();
            emitPopEcx();
            if (op == "+") {
                out_ << "add eax, ecx\n";
            } else {
                out_ << "mov edx, eax\n";
                out_ << "mov eax, ecx\n";
                out_ << "sub eax, edx\n";
            }
        }
    }

    void parseMultiplicative() {
        parsePrimary();
        while (checkOperator("*") || checkOperator("/") || checkOperator("%")) {
            string op = advance().text;
            emitPushEax();
            parsePrimary();
            emitPopEcx();
            if (op == "*") {
                out_ << "imul eax, ecx\n";
            } else {
                out_ << "push eax\n";
                out_ << "mov eax, ecx\n";
                out_ << "cdq\n";
                out_ << "idiv DWORD PTR [esp]\n";
                out_ << "add esp, 4\n";
                if (op == "%") {
                    out_ << "mov eax, edx\n";
                }
            }
        }
    }

    void parsePrimary() {
        if (match(TokenType::Number)) {
            out_ << "mov eax, " << previous().text << "\n";
        } else if (match(TokenType::Identifier)) {
            out_ << "mov eax, DWORD PTR " << addressOf(previous().text) << "\n";
        } else if (match(TokenType::LParen)) {
            parseExpression();
            expect(TokenType::RParen);
        } else {
            throw runtime_error("expected expression");
        }
    }

    void emitComparison(const string &op) {
        emitPopEcx();
        out_ << "cmp ecx, eax\n";
        if (op == "<") {
            out_ << "setl al\n";
        } else if (op == "<=") {
            out_ << "setle al\n";
        } else if (op == ">") {
            out_ << "setg al\n";
        } else if (op == ">=") {
            out_ << "setge al\n";
        } else if (op == "==") {
            out_ << "sete al\n";
        } else if (op == "!=") {
            out_ << "setne al\n";
        }
        out_ << "movzx eax, al\n";
    }

    void emitPreamble() {
        out_ << ".intel_syntax noprefix\n";
        out_ << ".global main\n";
        out_ << ".extern printf\n";
        out_ << ".data\n";
        out_ << "format_str:\n";
        out_ << ".asciz \"%d\\n\"\n";
        out_ << ".text\n";
        out_ << "main:\n";
        out_ << "push ebp\n";
        out_ << "mov ebp, esp\n";
        out_ << "sub esp, 0x100\n";
    }

    void emitEpilogue() {
        out_ << "add esp, 0x100\n";
        out_ << "leave\n";
        out_ << "ret\n";
    }

    void emitPushEax() {
        out_ << "push eax\n";
    }

    void emitPopEcx() {
        out_ << "pop ecx\n";
    }

    int nextOffset() {
        int offset = variableCount_ * 4 + 4;
        ++variableCount_;
        return offset;
    }

    int lookup(const string &name) const {
        map<string, int>::const_iterator it = variables_.find(name);
        if (it == variables_.end()) {
            throw runtime_error("undefined variable: " + name);
        }
        return it->second;
    }

    string addressOf(const string &name) const {
        int offset = lookup(name);
        if (offset > 0) {
            return "[ebp-" + to_string(offset) + "]";
        }
        return "[ebp+" + to_string(-offset) + "]";
    }

    bool match(TokenType type) {
        if (!check(type)) {
            return false;
        }
        advance();
        return true;
    }

    bool matchOperator(const string &op) {
        if (!checkOperator(op)) {
            return false;
        }
        advance();
        return true;
    }

    bool check(TokenType type) const {
        return peek().type == type;
    }

    bool checkOperator(const string &op) const {
        return peek().type == TokenType::Operator && peek().text == op;
    }

    const Token &advance() {
        if (!check(TokenType::End)) {
            ++pos_;
        }
        return previous();
    }

    const Token &peek() const {
        return tokens_[pos_];
    }

    const Token &previous() const {
        return tokens_[pos_ - 1];
    }

    void expect(TokenType type) {
        if (!match(type)) {
            throw runtime_error("unexpected token: " + peek().text);
        }
    }

    string expectIdentifier() {
        if (!match(TokenType::Identifier)) {
            throw runtime_error("expected identifier");
        }
        return previous().text;
    }

    void expectIdentifier(const string &name) {
        string actual = expectIdentifier();
        if (actual != name) {
            throw runtime_error("expected identifier: " + name);
        }
    }

    vector<Token> tokens_;
    size_t pos_ = 0;
    map<string, int> variables_;
    int variableCount_ = 0;
    bool returned_ = false;
    ostream &out_ = cout;
};

int main(int argc, char **argv) {
    if (argc != 2) {
        cerr << "usage: Compilerlab1 <input-file>\n";
        return 1;
    }

    ifstream input(argv[1]);
    if (!input) {
        cerr << "failed to open input file\n";
        return 1;
    }

    string source((istreambuf_iterator<char>(input)), istreambuf_iterator<char>());
    try {
        Lexer lexer(source);
        Parser parser(lexer.tokenize());
        parser.parse();
    } catch (const exception &error) {
        cerr << error.what() << "\n";
        return 1;
    }
    return 0;
}
