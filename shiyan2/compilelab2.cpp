#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

enum class TokenType {
    End,
    Identifier,
    Number,
    KwInt,
    KwVoid,
    KwReturn,
    KwIf,
    KwElse,
    KwWhile,
    KwContinue,
    KwBreak,
    Plus,
    Minus,
    Star,
    Slash,
    Percent,
    Assign,
    Less,
    LessEqual,
    Greater,
    GreaterEqual,
    Equal,
    NotEqual,
    Amp,
    Pipe,
    Caret,
    AndAnd,
    OrOr,
    Not,
    Tilde,
    Semicolon,
    Comma,
    LParen,
    RParen,
    LBrace,
    RBrace
};

struct Token {
    TokenType type;
    string text;
    int value;
};

class Lexer {
public:
    explicit Lexer(string input) : source(std::move(input)) {}

    Token next() {
        skipSpaceAndComments();
        if (pos >= source.size()) {
            return {TokenType::End, "", 0};
        }
        char ch = source[pos];
        if (isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
            size_t start = pos++;
            while (pos < source.size() &&
                   (isalnum(static_cast<unsigned char>(source[pos])) || source[pos] == '_')) {
                ++pos;
            }
            string text = source.substr(start, pos - start);
            if (text == "int") return {TokenType::KwInt, text, 0};
            if (text == "void") return {TokenType::KwVoid, text, 0};
            if (text == "return") return {TokenType::KwReturn, text, 0};
            if (text == "if") return {TokenType::KwIf, text, 0};
            if (text == "else") return {TokenType::KwElse, text, 0};
            if (text == "while") return {TokenType::KwWhile, text, 0};
            if (text == "continue") return {TokenType::KwContinue, text, 0};
            if (text == "break") return {TokenType::KwBreak, text, 0};
            return {TokenType::Identifier, text, 0};
        }
        if (isdigit(static_cast<unsigned char>(ch))) {
            size_t start = pos++;
            while (pos < source.size() && isdigit(static_cast<unsigned char>(source[pos]))) {
                ++pos;
            }
            string text = source.substr(start, pos - start);
            return {TokenType::Number, text, atoi(text.c_str())};
        }
        ++pos;
        switch (ch) {
            case '+': return {TokenType::Plus, "+", 0};
            case '-': return {TokenType::Minus, "-", 0};
            case '*': return {TokenType::Star, "*", 0};
            case '%': return {TokenType::Percent, "%", 0};
            case ';': return {TokenType::Semicolon, ";", 0};
            case ',': return {TokenType::Comma, ",", 0};
            case '(': return {TokenType::LParen, "(", 0};
            case ')': return {TokenType::RParen, ")", 0};
            case '{': return {TokenType::LBrace, "{", 0};
            case '}': return {TokenType::RBrace, "}", 0};
            case '~': return {TokenType::Tilde, "~", 0};
            case '/': return {TokenType::Slash, "/", 0};
            case '!':
                if (match('=')) return {TokenType::NotEqual, "!=", 0};
                return {TokenType::Not, "!", 0};
            case '=':
                if (match('=')) return {TokenType::Equal, "==", 0};
                return {TokenType::Assign, "=", 0};
            case '<':
                if (match('=')) return {TokenType::LessEqual, "<=", 0};
                return {TokenType::Less, "<", 0};
            case '>':
                if (match('=')) return {TokenType::GreaterEqual, ">=", 0};
                return {TokenType::Greater, ">", 0};
            case '&':
                if (match('&')) return {TokenType::AndAnd, "&&", 0};
                return {TokenType::Amp, "&", 0};
            case '|':
                if (match('|')) return {TokenType::OrOr, "||", 0};
                return {TokenType::Pipe, "|", 0};
            case '^': return {TokenType::Caret, "^", 0};
            default:
                throw runtime_error(string("unexpected character: ") + ch);
        }
    }

private:
    string source;
    size_t pos = 0;

    bool match(char expected) {
        if (pos < source.size() && source[pos] == expected) {
            ++pos;
            return true;
        }
        return false;
    }

    void skipSpaceAndComments() {
        while (pos < source.size()) {
            if (isspace(static_cast<unsigned char>(source[pos]))) {
                ++pos;
                continue;
            }
            if (source[pos] == '/' && pos + 1 < source.size() && source[pos + 1] == '/') {
                pos += 2;
                while (pos < source.size() && source[pos] != '\n') ++pos;
                continue;
            }
            if (source[pos] == '/' && pos + 1 < source.size() && source[pos + 1] == '*') {
                pos += 2;
                while (pos + 1 < source.size() && !(source[pos] == '*' && source[pos + 1] == '/')) {
                    ++pos;
                }
                if (pos + 1 >= source.size()) throw runtime_error("unterminated comment");
                pos += 2;
                continue;
            }
            break;
        }
    }
};

struct Variable {
    int offset;
    bool isParam;
};

class Parser {
public:
    explicit Parser(string input) : lexer(std::move(input)) {
        advance();
    }

    string parseProgram() {
        out.push_back(".intel_syntax noprefix");
        out.push_back(".global main");
        out.push_back(".data");
        out.push_back("format_str:");
        out.push_back(".asciz \"%d\\n\"");
        out.push_back(".extern printf");
        out.push_back(".text");
        while (current.type != TokenType::End) {
            parseFunction();
        }
        string result;
        for (const string &line : out) {
            result += line;
            result += '\n';
        }
        return result;
    }

private:
    Lexer lexer;
    Token current;
    vector<string> out;
    vector<map<string, Variable> > scopes;
    vector<pair<string, string> > loops;
    int localBytes = 0;
    int labelId = 0;
    size_t prologuePatch = 0;
    string currentFunctionEnd;

    void advance() {
        current = lexer.next();
    }

    bool accept(TokenType type) {
        if (current.type == type) {
            advance();
            return true;
        }
        return false;
    }

    void expect(TokenType type) {
        if (!accept(type)) {
            throw runtime_error("unexpected token: " + current.text);
        }
    }

    string expectIdentifier() {
        if (current.type != TokenType::Identifier) {
            throw runtime_error("identifier expected");
        }
        string name = current.text;
        advance();
        return name;
    }

    void emit(const string &line) {
        out.push_back(line);
    }

    string newLabel(const string &base) {
        return ".L_" + base + "_" + to_string(++labelId);
    }

    void parseFunction() {
        if (current.type != TokenType::KwInt && current.type != TokenType::KwVoid) {
            throw runtime_error("function return type expected");
        }
        advance();
        string name = expectIdentifier();
        expect(TokenType::LParen);
        vector<string> params;
        if (!accept(TokenType::RParen)) {
            if (accept(TokenType::KwVoid)) {
                expect(TokenType::RParen);
            } else {
                do {
                    expect(TokenType::KwInt);
                    params.push_back(expectIdentifier());
                } while (accept(TokenType::Comma));
                expect(TokenType::RParen);
            }
        }
        if (accept(TokenType::Semicolon)) {
            return;
        }

        scopes.clear();
        loops.clear();
        localBytes = 0;
        currentFunctionEnd = newLabel("func_end");
        scopes.push_back(map<string, Variable>());
        for (size_t i = 0; i < params.size(); ++i) {
            scopes.back()[params[i]] = {static_cast<int>(8 + (params.size() - 1 - i) * 4), true};
        }

        emit(name + ":");
        emit("push ebp");
        emit("mov ebp, esp");
        prologuePatch = out.size();
        emit("sub esp, 0");
        parseBlock(false);
        emit(currentFunctionEnd + ":");
        emit("mov esp, ebp");
        emit("pop ebp");
        emit("ret");
        out[prologuePatch] = "sub esp, " + to_string(align16(localBytes));
        scopes.clear();
    }

    int align16(int bytes) {
        if (bytes == 0) return 0;
        return ((bytes + 15) / 16) * 16;
    }

    void parseBlock(bool createScope) {
        expect(TokenType::LBrace);
        if (createScope) scopes.push_back(map<string, Variable>());
        while (current.type != TokenType::RBrace) {
            parseStatement();
        }
        expect(TokenType::RBrace);
        if (createScope) scopes.pop_back();
    }

    void parseStatement() {
        if (current.type == TokenType::KwInt) {
            parseDeclaration();
        } else if (current.type == TokenType::KwReturn) {
            parseReturn();
        } else if (current.type == TokenType::KwIf) {
            parseIf();
        } else if (current.type == TokenType::KwWhile) {
            parseWhile();
        } else if (current.type == TokenType::KwContinue) {
            parseContinue();
        } else if (current.type == TokenType::KwBreak) {
            parseBreak();
        } else if (current.type == TokenType::LBrace) {
            parseBlock(true);
        } else if (current.type == TokenType::Semicolon) {
            advance();
        } else if (current.type == TokenType::Identifier) {
            parseIdentifierStatement();
        } else {
            throw runtime_error("statement expected near: " + current.text);
        }
    }

    void parseDeclaration() {
        expect(TokenType::KwInt);
        do {
            string name = expectIdentifier();
            localBytes += 4;
            int offset = -localBytes;
            scopes.back()[name] = {offset, false};
            if (accept(TokenType::Assign)) {
                parseExpression();
                emit("mov DWORD PTR [ebp" + offsetText(offset) + "], eax");
            } else {
                emit("mov DWORD PTR [ebp" + offsetText(offset) + "], 0");
            }
        } while (accept(TokenType::Comma));
        expect(TokenType::Semicolon);
    }

    void parseReturn() {
        expect(TokenType::KwReturn);
        if (accept(TokenType::Semicolon)) {
            emit("mov eax, 0");
            emit("jmp " + currentFunctionEnd);
            return;
        }
        parseExpression();
        expect(TokenType::Semicolon);
        emit("jmp " + currentFunctionEnd);
    }

    void parseIf() {
        expect(TokenType::KwIf);
        expect(TokenType::LParen);
        parseExpression();
        expect(TokenType::RParen);
        string elseLabel = newLabel("if_else");
        string endLabel = newLabel("if_end");
        emit("cmp eax, 0");
        emit("je " + elseLabel);
        parseStatement();
        if (accept(TokenType::KwElse)) {
            emit("jmp " + endLabel);
            emit(elseLabel + ":");
            parseStatement();
            emit(endLabel + ":");
        } else {
            emit(elseLabel + ":");
        }
    }

    void parseWhile() {
        expect(TokenType::KwWhile);
        string condLabel = newLabel("while_cond");
        string endLabel = newLabel("while_end");
        loops.push_back(make_pair(condLabel, endLabel));
        emit(condLabel + ":");
        expect(TokenType::LParen);
        parseExpression();
        expect(TokenType::RParen);
        emit("cmp eax, 0");
        emit("je " + endLabel);
        parseStatement();
        emit("jmp " + condLabel);
        emit(endLabel + ":");
        loops.pop_back();
    }

    void parseContinue() {
        expect(TokenType::KwContinue);
        expect(TokenType::Semicolon);
        if (loops.empty()) throw runtime_error("continue outside loop");
        emit("jmp " + loops.back().first);
    }

    void parseBreak() {
        expect(TokenType::KwBreak);
        expect(TokenType::Semicolon);
        if (loops.empty()) throw runtime_error("break outside loop");
        emit("jmp " + loops.back().second);
    }

    void parseIdentifierStatement() {
        string name = expectIdentifier();
        if (accept(TokenType::Assign)) {
            parseExpression();
            expect(TokenType::Semicolon);
            Variable variable = lookup(name);
            emit("mov DWORD PTR [ebp" + offsetText(variable.offset) + "], eax");
        } else if (accept(TokenType::LParen)) {
            parseCallAfterName(name);
            expect(TokenType::Semicolon);
        } else {
            throw runtime_error("assignment or function call expected");
        }
    }

    void parseExpression() {
        parseLogicalOr();
    }

    void parseLogicalOr() {
        parseLogicalAnd();
        while (accept(TokenType::OrOr)) {
            emit("push eax");
            parseLogicalAnd();
            emit("pop ecx");
            emit("or eax, ecx");
            normalizeBool();
        }
    }

    void parseLogicalAnd() {
        parseBitOr();
        while (accept(TokenType::AndAnd)) {
            emit("push eax");
            parseBitOr();
            emit("pop ecx");
            emit("cmp ecx, 0");
            emit("setne cl");
            emit("movzx ecx, cl");
            emit("cmp eax, 0");
            emit("setne al");
            emit("movzx eax, al");
            emit("and eax, ecx");
        }
    }

    void parseBitOr() {
        parseBitXor();
        while (accept(TokenType::Pipe)) {
            emit("push eax");
            parseBitXor();
            emit("pop ecx");
            emit("or eax, ecx");
        }
    }

    void parseBitXor() {
        parseBitAnd();
        while (accept(TokenType::Caret)) {
            emit("push eax");
            parseBitAnd();
            emit("pop ecx");
            emit("xor eax, ecx");
        }
    }

    void parseBitAnd() {
        parseEquality();
        while (accept(TokenType::Amp)) {
            emit("push eax");
            parseEquality();
            emit("pop ecx");
            emit("and eax, ecx");
        }
    }

    void parseEquality() {
        parseRelational();
        while (current.type == TokenType::Equal || current.type == TokenType::NotEqual) {
            TokenType op = current.type;
            advance();
            emit("push eax");
            parseRelational();
            emit("pop ecx");
            emit("cmp ecx, eax");
            emit(op == TokenType::Equal ? "sete al" : "setne al");
            emit("movzx eax, al");
        }
    }

    void parseRelational() {
        parseAdditive();
        while (current.type == TokenType::Less || current.type == TokenType::LessEqual ||
               current.type == TokenType::Greater || current.type == TokenType::GreaterEqual) {
            TokenType op = current.type;
            advance();
            emit("push eax");
            parseAdditive();
            emit("pop ecx");
            emit("cmp ecx, eax");
            if (op == TokenType::Less) emit("setl al");
            if (op == TokenType::LessEqual) emit("setle al");
            if (op == TokenType::Greater) emit("setg al");
            if (op == TokenType::GreaterEqual) emit("setge al");
            emit("movzx eax, al");
        }
    }

    void parseAdditive() {
        parseMultiplicative();
        while (current.type == TokenType::Plus || current.type == TokenType::Minus) {
            TokenType op = current.type;
            advance();
            emit("push eax");
            parseMultiplicative();
            emit("pop ecx");
            if (op == TokenType::Plus) {
                emit("add eax, ecx");
            } else {
                emit("sub ecx, eax");
                emit("mov eax, ecx");
            }
        }
    }

    void parseMultiplicative() {
        parseUnary();
        while (current.type == TokenType::Star || current.type == TokenType::Slash ||
               current.type == TokenType::Percent) {
            TokenType op = current.type;
            advance();
            emit("push eax");
            parseUnary();
            emit("pop ecx");
            if (op == TokenType::Star) {
                emit("imul eax, ecx");
            } else {
                emit("push eax");
                emit("mov eax, ecx");
                emit("cdq");
                emit("pop ecx");
                emit("idiv ecx");
                if (op == TokenType::Percent) {
                    emit("mov eax, edx");
                }
            }
        }
    }

    void parseUnary() {
        if (accept(TokenType::Minus)) {
            parseUnary();
            emit("neg eax");
        } else if (accept(TokenType::Not)) {
            parseUnary();
            emit("cmp eax, 0");
            emit("sete al");
            emit("movzx eax, al");
        } else if (accept(TokenType::Tilde)) {
            parseUnary();
            emit("not eax");
        } else {
            parsePrimary();
        }
    }

    void parsePrimary() {
        if (current.type == TokenType::Number) {
            emit("mov eax, " + to_string(current.value));
            advance();
        } else if (current.type == TokenType::Identifier) {
            string name = current.text;
            advance();
            if (accept(TokenType::LParen)) {
                parseCallAfterName(name);
            } else {
                Variable variable = lookup(name);
                emit("mov eax, DWORD PTR [ebp" + offsetText(variable.offset) + "]");
            }
        } else if (accept(TokenType::LParen)) {
            parseExpression();
            expect(TokenType::RParen);
        } else {
            throw runtime_error("expression expected near: " + current.text);
        }
    }

    void parseCallAfterName(const string &name) {
        int argc = 0;
        if (!accept(TokenType::RParen)) {
            do {
                parseExpression();
                emit("push eax");
                ++argc;
            } while (accept(TokenType::Comma));
            expect(TokenType::RParen);
        }
        if (name == "println_int") {
            if (argc != 1) throw runtime_error("println_int expects one argument");
            emit("push offset format_str");
            emit("call printf");
            emit("add esp, 8");
            emit("mov eax, 0");
        } else {
            emit("call " + name);
            if (argc > 0) emit("add esp, " + to_string(argc * 4));
        }
    }

    Variable lookup(const string &name) {
        for (int i = static_cast<int>(scopes.size()) - 1; i >= 0; --i) {
            map<string, Variable>::const_iterator it = scopes[i].find(name);
            if (it != scopes[i].end()) return it->second;
        }
        throw runtime_error("unknown variable: " + name);
    }

    string offsetText(int offset) {
        if (offset < 0) return to_string(offset);
        return "+" + to_string(offset);
    }

    void normalizeBool() {
        emit("cmp eax, 0");
        emit("setne al");
        emit("movzx eax, al");
    }
};

int main(int argc, char **argv) {
    if (argc != 2) {
        cerr << "usage: Compilerlab4 <source-file>\n";
        return 1;
    }
    ifstream input(argv[1]);
    if (!input) {
        cerr << "cannot open input file\n";
        return 1;
    }
    stringstream buffer;
    buffer << input.rdbuf();
    try {
        Parser parser(buffer.str());
        cout << parser.parseProgram();
    } catch (const exception &error) {
        cerr << "compile error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
