#include <cctype>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace std;

enum class TokenKind {
    End,
    Identifier,
    Number,
    Keyword,
    Symbol,
};

struct Token {
    TokenKind kind;
    string text;
    long long value;
};

class Lexer {
public:
    explicit Lexer(string source) : source_(std::move(source)) {
        next();
    }

    const Token &peek() const {
        return current_;
    }

    Token take() {
        Token token = current_;
        next();
        return token;
    }

private:
    string source_;
    size_t pos_ = 0;
    Token current_;

    static bool isKeyword(const string &text) {
        return text == "int" || text == "return" || text == "main" || text == "void" ||
               text == "if" || text == "else" || text == "while" ||
               text == "continue" || text == "break";
    }

    void skipSpaceAndComments() {
        while (pos_ < source_.size()) {
            if (isspace(static_cast<unsigned char>(source_[pos_]))) {
                ++pos_;
                continue;
            }
            if (source_[pos_] == '/' && pos_ + 1 < source_.size() && source_[pos_ + 1] == '/') {
                pos_ += 2;
                while (pos_ < source_.size() && source_[pos_] != '\n') {
                    ++pos_;
                }
                continue;
            }
            if (source_[pos_] == '/' && pos_ + 1 < source_.size() && source_[pos_ + 1] == '*') {
                pos_ += 2;
                while (pos_ + 1 < source_.size() && !(source_[pos_] == '*' && source_[pos_ + 1] == '/')) {
                    ++pos_;
                }
                if (pos_ + 1 >= source_.size()) {
                    throw runtime_error("unterminated block comment");
                }
                pos_ += 2;
                continue;
            }
            break;
        }
    }

    void next() {
        skipSpaceAndComments();
        if (pos_ >= source_.size()) {
            current_ = {TokenKind::End, "", 0};
            return;
        }

        const char ch = source_[pos_];
        if (isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
            const size_t start = pos_++;
            while (pos_ < source_.size() &&
                   (isalnum(static_cast<unsigned char>(source_[pos_])) || source_[pos_] == '_')) {
                ++pos_;
            }
            string text = source_.substr(start, pos_ - start);
            current_ = {isKeyword(text) ? TokenKind::Keyword : TokenKind::Identifier, text, 0};
            return;
        }

        if (isdigit(static_cast<unsigned char>(ch))) {
            const size_t start = pos_++;
            while (pos_ < source_.size() && isdigit(static_cast<unsigned char>(source_[pos_]))) {
                ++pos_;
            }
            string text = source_.substr(start, pos_ - start);
            current_ = {TokenKind::Number, text, stoll(text)};
            return;
        }

        if (pos_ + 1 < source_.size()) {
            string two = source_.substr(pos_, 2);
            if (two == "<=" || two == ">=" || two == "==" || two == "!=" ||
                two == "&&" || two == "||") {
                pos_ += 2;
                current_ = {TokenKind::Symbol, two, 0};
                return;
            }
        }

        const string one(1, ch);
        const string symbols = ";{}(),=+-*/%<>&|^!~";
        if (symbols.find(ch) != string::npos) {
            ++pos_;
            current_ = {TokenKind::Symbol, one, 0};
            return;
        }

        throw runtime_error("unexpected character: " + one);
    }
};

struct Expr {
    enum class Kind {
        Number,
        Variable,
        Unary,
        Binary,
        Call,
    };

    explicit Expr(Kind kind) : kind(kind) {}

    Kind kind;
    long long value = 0;
    string name;
    string op;
    unique_ptr<Expr> lhs;
    unique_ptr<Expr> rhs;
    vector<unique_ptr<Expr>> args;
};

struct DeclItem {
    string name;
    unique_ptr<Expr> init;
    int offset = 0;
};

struct Stmt {
    enum class Kind {
        Block,
        Decl,
        Assign,
        Return,
        If,
        While,
        Break,
        Continue,
        ExprStmt,
    };

    explicit Stmt(Kind kind) : kind(kind) {}

    Kind kind;
    vector<unique_ptr<Stmt>> body;
    vector<DeclItem> decls;
    string name;
    unique_ptr<Expr> expr;
    unique_ptr<Expr> cond;
    unique_ptr<Stmt> thenStmt;
    unique_ptr<Stmt> elseStmt;
};

struct Function {
    string returnType;
    string name;
    vector<string> params;
    unique_ptr<Stmt> body;
    int stackSize = 0;
};

class Parser {
public:
    explicit Parser(string source) : lexer_(std::move(source)) {}

    vector<Function> parseProgram() {
        vector<Function> functions;
        while (!isEnd()) {
            functions.push_back(parseFunction());
        }
        return functions;
    }

private:
    Lexer lexer_;

    bool isEnd() const {
        return lexer_.peek().kind == TokenKind::End;
    }

    bool check(const string &text) const {
        return lexer_.peek().text == text;
    }

    bool checkKind(TokenKind kind) const {
        return lexer_.peek().kind == kind;
    }

    Token peekNext() const {
        Lexer copy = lexer_;
        copy.take();
        return copy.peek();
    }

    bool match(const string &text) {
        if (check(text)) {
            lexer_.take();
            return true;
        }
        return false;
    }

    void expect(const string &text) {
        if (!match(text)) {
            throw runtime_error("expected '" + text + "', got '" + lexer_.peek().text + "'");
        }
    }

    string expectIdentifier() {
        Token token = lexer_.peek();
        if (token.kind != TokenKind::Identifier && !(token.kind == TokenKind::Keyword && token.text == "main")) {
            throw runtime_error("expected identifier, got '" + token.text + "'");
        }
        lexer_.take();
        return token.text;
    }

    string parseType() {
        if (match("int")) {
            return "int";
        }
        if (match("void")) {
            return "void";
        }
        throw runtime_error("expected type, got '" + lexer_.peek().text + "'");
    }

    Function parseFunction() {
        Function function;
        function.returnType = parseType();
        function.name = expectIdentifier();
        expect("(");
        if (!check(")")) {
            if (check("void")) {
                lexer_.take();
                if (!check(")")) {
                    function.params.push_back(expectIdentifier());
                    while (match(",")) {
                        parseType();
                        function.params.push_back(expectIdentifier());
                    }
                }
            } else {
                parseType();
                function.params.push_back(expectIdentifier());
                while (match(",")) {
                    parseType();
                    function.params.push_back(expectIdentifier());
                }
            }
        }
        expect(")");
        function.body = parseBlock();
        return function;
    }

    unique_ptr<Stmt> parseBlock() {
        expect("{");
        unique_ptr<Stmt> block(new Stmt(Stmt::Kind::Block));
        while (!check("}")) {
            if (isEnd()) {
                throw runtime_error("expected '}' before end of file");
            }
            block->body.push_back(parseStatement());
        }
        expect("}");
        return block;
    }

    unique_ptr<Stmt> parseStatement() {
        if (match(";")) {
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::ExprStmt));
            stmt->expr = makeNumber(0);
            return stmt;
        }
        if (check("{")) {
            return parseBlock();
        }
        if (check("int")) {
            return parseDeclaration();
        }
        if (match("return")) {
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::Return));
            if (!check(";")) {
                stmt->expr = parseExpression();
            }
            expect(";");
            return stmt;
        }
        if (match("if")) {
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::If));
            expect("(");
            stmt->cond = parseExpression();
            expect(")");
            stmt->thenStmt = parseStatement();
            if (match("else")) {
                stmt->elseStmt = parseStatement();
            }
            return stmt;
        }
        if (match("while")) {
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::While));
            expect("(");
            stmt->cond = parseExpression();
            expect(")");
            stmt->thenStmt = parseStatement();
            return stmt;
        }
        if (match("break")) {
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::Break));
            expect(";");
            return stmt;
        }
        if (match("continue")) {
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::Continue));
            expect(";");
            return stmt;
        }

        if ((checkKind(TokenKind::Identifier) || (lexer_.peek().kind == TokenKind::Keyword && lexer_.peek().text == "main")) &&
            peekNext().text == "=") {
            Token first = lexer_.take();
            expect("=");
            unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::Assign));
            stmt->name = first.text;
            stmt->expr = parseExpression();
            expect(";");
            return stmt;
        }

        unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::ExprStmt));
        stmt->expr = parseExpression();
        expect(";");
        return stmt;
    }

    unique_ptr<Stmt> parseDeclaration() {
        expect("int");
        unique_ptr<Stmt> stmt(new Stmt(Stmt::Kind::Decl));
        do {
            DeclItem item;
            item.name = expectIdentifier();
            if (match("=")) {
                item.init = parseExpression();
            }
            stmt->decls.push_back(std::move(item));
        } while (match(","));
        expect(";");
        return stmt;
    }

    unique_ptr<Expr> makeNumber(long long value) {
        unique_ptr<Expr> expr(new Expr(Expr::Kind::Number));
        expr->value = value;
        return expr;
    }

    unique_ptr<Expr> makeVariable(const string &name) {
        unique_ptr<Expr> expr(new Expr(Expr::Kind::Variable));
        expr->name = name;
        return expr;
    }

    unique_ptr<Expr> makeUnary(const string &op, unique_ptr<Expr> operand) {
        unique_ptr<Expr> expr(new Expr(Expr::Kind::Unary));
        expr->op = op;
        expr->lhs = std::move(operand);
        return expr;
    }

    unique_ptr<Expr> makeBinary(const string &op, unique_ptr<Expr> lhs, unique_ptr<Expr> rhs) {
        unique_ptr<Expr> expr(new Expr(Expr::Kind::Binary));
        expr->op = op;
        expr->lhs = std::move(lhs);
        expr->rhs = std::move(rhs);
        return expr;
    }

    unique_ptr<Expr> makeCall(const string &name, vector<unique_ptr<Expr>> args) {
        unique_ptr<Expr> expr(new Expr(Expr::Kind::Call));
        expr->name = name;
        expr->args = std::move(args);
        return expr;
    }

    unique_ptr<Expr> parseExpression() {
        return parseLogicalOr();
    }

    unique_ptr<Expr> parseLogicalOr() {
        unique_ptr<Expr> expr = parseLogicalAnd();
        while (match("||")) {
            expr = makeBinary("||", std::move(expr), parseLogicalAnd());
        }
        return expr;
    }

    unique_ptr<Expr> parseLogicalAnd() {
        unique_ptr<Expr> expr = parseBitwiseOr();
        while (match("&&")) {
            expr = makeBinary("&&", std::move(expr), parseBitwiseOr());
        }
        return expr;
    }

    unique_ptr<Expr> parseBitwiseOr() {
        unique_ptr<Expr> expr = parseBitwiseXor();
        while (match("|")) {
            expr = makeBinary("|", std::move(expr), parseBitwiseXor());
        }
        return expr;
    }

    unique_ptr<Expr> parseBitwiseXor() {
        unique_ptr<Expr> expr = parseBitwiseAnd();
        while (match("^")) {
            expr = makeBinary("^", std::move(expr), parseBitwiseAnd());
        }
        return expr;
    }

    unique_ptr<Expr> parseBitwiseAnd() {
        unique_ptr<Expr> expr = parseEquality();
        while (match("&")) {
            expr = makeBinary("&", std::move(expr), parseEquality());
        }
        return expr;
    }

    unique_ptr<Expr> parseEquality() {
        unique_ptr<Expr> expr = parseRelational();
        while (check("==") || check("!=")) {
            string op = lexer_.take().text;
            expr = makeBinary(op, std::move(expr), parseRelational());
        }
        return expr;
    }

    unique_ptr<Expr> parseRelational() {
        unique_ptr<Expr> expr = parseAdditive();
        while (check("<") || check("<=") || check(">") || check(">=")) {
            string op = lexer_.take().text;
            expr = makeBinary(op, std::move(expr), parseAdditive());
        }
        return expr;
    }

    unique_ptr<Expr> parseAdditive() {
        unique_ptr<Expr> expr = parseMultiplicative();
        while (check("+") || check("-")) {
            string op = lexer_.take().text;
            expr = makeBinary(op, std::move(expr), parseMultiplicative());
        }
        return expr;
    }

    unique_ptr<Expr> parseMultiplicative() {
        unique_ptr<Expr> expr = parseUnary();
        while (check("*") || check("/") || check("%")) {
            string op = lexer_.take().text;
            expr = makeBinary(op, std::move(expr), parseUnary());
        }
        return expr;
    }

    unique_ptr<Expr> parseUnary() {
        if (check("-") || check("!") || check("~")) {
            string op = lexer_.take().text;
            return makeUnary(op, parseUnary());
        }
        return parsePrimary();
    }

    vector<unique_ptr<Expr>> parseArguments() {
        vector<unique_ptr<Expr>> args;
        if (!check(")")) {
            do {
                args.push_back(parseExpression());
            } while (match(","));
        }
        return args;
    }

    unique_ptr<Expr> parseExpressionAfterIdentifier(const string &name) {
        if (match("(")) {
            vector<unique_ptr<Expr>> args = parseArguments();
            expect(")");
            return makeCall(name, std::move(args));
        }
        return makeVariable(name);
    }

    unique_ptr<Expr> parsePrimary() {
        if (checkKind(TokenKind::Number)) {
            long long value = lexer_.take().value;
            return makeNumber(value);
        }
        if (checkKind(TokenKind::Identifier) || (lexer_.peek().kind == TokenKind::Keyword && lexer_.peek().text == "main")) {
            string name = lexer_.take().text;
            return parseExpressionAfterIdentifier(name);
        }
        if (match("(")) {
            unique_ptr<Expr> expr = parseExpression();
            expect(")");
            return expr;
        }
        throw runtime_error("expected expression, got '" + lexer_.peek().text + "'");
    }
};

class CodeGenerator {
public:
    explicit CodeGenerator(vector<Function> functions) : functions_(std::move(functions)) {}

    string generate() {
        allocateLocals();

        out_ << ".intel_syntax noprefix\n";
        out_ << ".global main\n";
        out_ << ".data\n";
        out_ << "format_str:\n";
        out_ << ".asciz \"%d\\n\"\n";
        out_ << ".extern printf\n";
        out_ << ".text\n";

        for (Function &function : functions_) {
            generateFunction(function);
        }

        return out_.str();
    }

private:
    struct Symbol {
        int offset;
    };

    vector<Function> functions_;
    ostringstream out_;
    vector<map<string, Symbol>> scopes_;
    vector<pair<string, string>> loopLabels_;
    string currentReturnLabel_;
    int labelId_ = 0;

    string newLabel(const string &prefix) {
        return ".L_" + prefix + "_" + to_string(++labelId_);
    }

    static string memory(int offset) {
        if (offset < 0) {
            return "DWORD PTR [ebp-" + to_string(-offset) + "]";
        }
        return "DWORD PTR [ebp+" + to_string(offset) + "]";
    }

    void allocateLocals() {
        for (Function &function : functions_) {
            int localBytes = 4;  // Reserve [ebp-4] for the callee-saved ebx register.
            assignLocalOffsets(function.body.get(), localBytes);
            function.stackSize = ((localBytes + 15) / 16) * 16;
        }
    }

    void assignLocalOffsets(Stmt *stmt, int &localBytes) {
        if (stmt == nullptr) {
            return;
        }
        switch (stmt->kind) {
            case Stmt::Kind::Block:
                for (const unique_ptr<Stmt> &child : stmt->body) {
                    assignLocalOffsets(child.get(), localBytes);
                }
                break;
            case Stmt::Kind::Decl:
                for (DeclItem &item : stmt->decls) {
                    localBytes += 4;
                    item.offset = -localBytes;
                }
                break;
            case Stmt::Kind::If:
                assignLocalOffsets(stmt->thenStmt.get(), localBytes);
                assignLocalOffsets(stmt->elseStmt.get(), localBytes);
                break;
            case Stmt::Kind::While:
                assignLocalOffsets(stmt->thenStmt.get(), localBytes);
                break;
            default:
                break;
        }
    }

    Symbol lookup(const string &name) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                return found->second;
            }
        }
        throw runtime_error("undefined variable: " + name);
    }

    void enterScope() {
        scopes_.push_back(map<string, Symbol>());
    }

    void leaveScope() {
        scopes_.pop_back();
    }

    void addSymbol(const string &name, int offset) {
        scopes_.back()[name] = Symbol{offset};
    }

    void generateFunction(Function &function) {
        out_ << function.name << ":\n";
        out_ << "push ebp\n";
        out_ << "mov ebp, esp\n";
        if (function.stackSize > 0) {
            out_ << "sub esp, " << function.stackSize << "\n";
        }
        out_ << "mov DWORD PTR [ebp-4], ebx\n";

        scopes_.clear();
        enterScope();
        for (size_t i = 0; i < function.params.size(); ++i) {
            addSymbol(function.params[i], 8 + static_cast<int>(i) * 4);
        }

        currentReturnLabel_ = newLabel("return_" + function.name);
        generateStmt(function.body.get());
        out_ << "mov eax, 0\n";
        out_ << currentReturnLabel_ << ":\n";
        out_ << "mov ebx, DWORD PTR [ebp-4]\n";
        out_ << "leave\n";
        out_ << "ret\n";
        leaveScope();
    }

    void generateStmt(Stmt *stmt) {
        switch (stmt->kind) {
            case Stmt::Kind::Block:
                enterScope();
                for (const unique_ptr<Stmt> &child : stmt->body) {
                    generateStmt(child.get());
                }
                leaveScope();
                break;

            case Stmt::Kind::Decl:
                for (DeclItem &item : stmt->decls) {
                    addSymbol(item.name, item.offset);
                    if (item.init) {
                        generateExpr(item.init.get());
                        out_ << "pop eax\n";
                        out_ << "mov " << memory(item.offset) << ", eax\n";
                    } else {
                        out_ << "mov " << memory(item.offset) << ", 0\n";
                    }
                }
                break;

            case Stmt::Kind::Assign: {
                Symbol symbol = lookup(stmt->name);
                generateExpr(stmt->expr.get());
                out_ << "pop eax\n";
                out_ << "mov " << memory(symbol.offset) << ", eax\n";
                break;
            }

            case Stmt::Kind::Return:
                if (stmt->expr) {
                    generateExpr(stmt->expr.get());
                    out_ << "pop eax\n";
                } else {
                    out_ << "mov eax, 0\n";
                }
                out_ << "jmp " << currentReturnLabel_ << "\n";
                break;

            case Stmt::Kind::If: {
                const string elseLabel = newLabel("if_else");
                const string endLabel = newLabel("if_end");
                generateExpr(stmt->cond.get());
                out_ << "pop eax\n";
                out_ << "cmp eax, 0\n";
                out_ << "je " << (stmt->elseStmt ? elseLabel : endLabel) << "\n";
                generateStmt(stmt->thenStmt.get());
                if (stmt->elseStmt) {
                    out_ << "jmp " << endLabel << "\n";
                    out_ << elseLabel << ":\n";
                    generateStmt(stmt->elseStmt.get());
                }
                out_ << endLabel << ":\n";
                break;
            }

            case Stmt::Kind::While: {
                const string condLabel = newLabel("while_cond");
                const string endLabel = newLabel("while_end");
                loopLabels_.push_back(make_pair(condLabel, endLabel));
                out_ << condLabel << ":\n";
                generateExpr(stmt->cond.get());
                out_ << "pop eax\n";
                out_ << "cmp eax, 0\n";
                out_ << "je " << endLabel << "\n";
                generateStmt(stmt->thenStmt.get());
                out_ << "jmp " << condLabel << "\n";
                out_ << endLabel << ":\n";
                loopLabels_.pop_back();
                break;
            }

            case Stmt::Kind::Break:
                if (loopLabels_.empty()) {
                    throw runtime_error("break outside loop");
                }
                out_ << "jmp " << loopLabels_.back().second << "\n";
                break;

            case Stmt::Kind::Continue:
                if (loopLabels_.empty()) {
                    throw runtime_error("continue outside loop");
                }
                out_ << "jmp " << loopLabels_.back().first << "\n";
                break;

            case Stmt::Kind::ExprStmt:
                generateExpr(stmt->expr.get());
                out_ << "pop eax\n";
                break;
        }
    }

    void generateExpr(Expr *expr) {
        switch (expr->kind) {
            case Expr::Kind::Number:
                out_ << "push " << expr->value << "\n";
                break;

            case Expr::Kind::Variable: {
                Symbol symbol = lookup(expr->name);
                out_ << "mov eax, " << memory(symbol.offset) << "\n";
                out_ << "push eax\n";
                break;
            }

            case Expr::Kind::Unary:
                generateExpr(expr->lhs.get());
                out_ << "pop eax\n";
                if (expr->op == "-") {
                    out_ << "neg eax\n";
                } else if (expr->op == "!") {
                    out_ << "cmp eax, 0\n";
                    out_ << "sete al\n";
                    out_ << "movzx eax, al\n";
                } else if (expr->op == "~") {
                    out_ << "not eax\n";
                }
                out_ << "push eax\n";
                break;

            case Expr::Kind::Binary:
                generateExpr(expr->lhs.get());
                generateExpr(expr->rhs.get());
                out_ << "pop ebx\n";
                out_ << "pop eax\n";
                generateBinaryOp(expr->op);
                out_ << "push eax\n";
                break;

            case Expr::Kind::Call:
                generateCall(expr);
                break;
        }
    }

    void generateBinaryOp(const string &op) {
        if (op == "+") {
            out_ << "add eax, ebx\n";
        } else if (op == "-") {
            out_ << "sub eax, ebx\n";
        } else if (op == "*") {
            out_ << "imul eax, ebx\n";
        } else if (op == "/") {
            out_ << "cdq\n";
            out_ << "idiv ebx\n";
        } else if (op == "%") {
            out_ << "cdq\n";
            out_ << "idiv ebx\n";
            out_ << "mov eax, edx\n";
        } else if (op == "&") {
            out_ << "and eax, ebx\n";
        } else if (op == "|") {
            out_ << "or eax, ebx\n";
        } else if (op == "^") {
            out_ << "xor eax, ebx\n";
        } else if (op == "<" || op == "<=" || op == ">" || op == ">=" || op == "==" || op == "!=") {
            out_ << "cmp eax, ebx\n";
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
            } else {
                out_ << "setne al\n";
            }
            out_ << "movzx eax, al\n";
        } else if (op == "&&") {
            out_ << "cmp eax, 0\n";
            out_ << "setne al\n";
            out_ << "movzx eax, al\n";
            out_ << "cmp ebx, 0\n";
            out_ << "setne bl\n";
            out_ << "movzx ebx, bl\n";
            out_ << "and eax, ebx\n";
        } else if (op == "||") {
            out_ << "cmp eax, 0\n";
            out_ << "setne al\n";
            out_ << "movzx eax, al\n";
            out_ << "cmp ebx, 0\n";
            out_ << "setne bl\n";
            out_ << "movzx ebx, bl\n";
            out_ << "or eax, ebx\n";
        } else {
            throw runtime_error("unknown binary operator: " + op);
        }
    }

    void generateCall(Expr *expr) {
        if (expr->name == "println_int") {
            if (expr->args.size() != 1) {
                throw runtime_error("println_int expects one argument");
            }
            generateExpr(expr->args[0].get());
            out_ << "push offset format_str\n";
            out_ << "call printf\n";
            out_ << "add esp, 8\n";
            out_ << "push eax\n";
            return;
        }

        for (auto it = expr->args.rbegin(); it != expr->args.rend(); ++it) {
            generateExpr(it->get());
        }
        out_ << "call " << expr->name << "\n";
        if (!expr->args.empty()) {
            out_ << "add esp, " << expr->args.size() * 4 << "\n";
        }
        out_ << "push eax\n";
    }
};

static string readFile(const string &path) {
    ifstream input(path.c_str(), ios::in | ios::binary);
    if (!input) {
        throw runtime_error("failed to open input file: " + path);
    }
    ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

int main(int argc, char **argv) {
    if (argc != 2) {
        cerr << "usage: " << argv[0] << " <input-file>\n";
        return 1;
    }

    try {
        Parser parser(readFile(argv[1]));
        vector<Function> functions = parser.parseProgram();
        CodeGenerator generator(std::move(functions));
        cout << generator.generate();
    } catch (const exception &error) {
        cerr << "error: " << error.what() << "\n";
        return 1;
    }

    return 0;
}
