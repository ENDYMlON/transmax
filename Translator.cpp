#include "Translator.h"
#include <sstream>

// ------------------------------------------------------------
// Конструктор и вспомогательные методы
// ------------------------------------------------------------
Translator::Translator(std::istream& in)
    : _scanner(in), _labelCounter(0), _currentScope(GlobalScope), _insideFunction(false) {
    _currentLexem = _scanner.getNextToken();
}

void Translator::nextToken() {
    _currentLexem = _scanner.getNextToken();
}

void Translator::ungetToken(const Token& t) {
    _currentLexem = t;
}

std::shared_ptr<MemoryOperand> Translator::allocTemp(Scope scope) {
    return _symTable.alloc(scope);
}

Scope Translator::enterScope() {
    static int nextScope = 0;
    return ++nextScope;
}

void Translator::exitScope(Scope /*scope*/) {
    // В данной реализации ничего не делаем (можно было бы удалять переменные)
}

void Translator::generateAtom(std::unique_ptr<Atom> atom, Scope scope) {
    try {
        std::cout << "generateAtom: entered" << std::endl;
        if (!atom) {
            std::cout << "generateAtom: atom is null!" << std::endl;
            return;
        }
        std::cout << "generateAtom: atom is not null" << std::endl;

        std::cout << "generateAtom: calling toString()" << std::endl;
        std::string str = atom->toString();
        std::cout << "generateAtom: toString() returned: " << str << std::endl;

        std::cout << "generateAtom: scope = " << scope << std::endl;
        std::cout << "generateAtom: before _atoms[scope].push_back" << std::endl;
        _atoms[scope].push_back(std::move(atom));
        std::cout << "generateAtom: push_back succeeded" << std::endl;
        std::cout << "generateAtom: size = " << _atoms[scope].size() << std::endl;
    }
    catch (const std::exception& e) {
        std::cout << "generateAtom: caught exception: " << e.what() << std::endl;
        throw;
    }
    catch (...) {
        std::cout << "generateAtom: caught unknown exception" << std::endl;
        throw;
    }
}

void Translator::syntaxError(const std::string& message, const std::string& expected) {
    std::string err = "Syntax error: " + message;
    if (!expected.empty()) err += ", expected " + expected;
    throw std::runtime_error(err);
}

void Translator::lexicalError(const std::string& message) {
    throw std::runtime_error("Lexical error: " + message);
}

// ------------------------------------------------------------
// Трансляция программы
// ------------------------------------------------------------
bool Translator::translate() {
    parseProgram();
    // Проверка наличия main
    bool mainFound = false;
    for (const auto& rec : _symTable) {
        if (rec._name == "main" && rec._kind == SymbolTable::RecordKind::func) {
            mainFound = true;
            break;
        }
    }
    if (!mainFound)
        syntaxError("Function 'main' not found");
    return true;
}

// ------------------------------------------------------------
// Парсер верхнего уровня
// ------------------------------------------------------------
void Translator::parseProgram() {
    while (_currentLexem.type() != eof) {
        if (_currentLexem.type() == kwint || _currentLexem.type() == kwchar) {
            Token typeToken = _currentLexem;
            nextToken();
            if (_currentLexem.type() == id) {
                std::string name = _currentLexem.getString();
                nextToken();
                if (_currentLexem.type() == lpar) {
                    // Это функция – передаём уже прочитанные токены
                    parseFunctionDef(typeToken, name);
                }
                else {
                    // Это объявление переменной – возвращаем id и тип
                    ungetToken(Token(id, name));
                    ungetToken(typeToken);
                    parseDeclareStmt();
                }
            }
            else {
                syntaxError("Expected identifier after type");
            }
        }
        else {
            syntaxError("Expected declaration or function definition");
        }
    }
}

// ------------------------------------------------------------
// Объявление переменных
// ------------------------------------------------------------
void Translator::parseDeclareStmt() {
    SymbolTable::RecordType type;
    if (_currentLexem.type() == kwint) type = SymbolTable::RecordType::integer;
    else if (_currentLexem.type() == kwchar) type = SymbolTable::RecordType::chr;
    else syntaxError("Expected type");

    nextToken();
    if (_currentLexem.type() != id) syntaxError("Expected identifier");

    do {
        std::string name = _currentLexem.getString();
        nextToken();
        auto varOp = _symTable.addVar(name, _currentScope, type);
        if (!varOp)
            syntaxError("Variable '" + name + "' already declared in this scope");
        if (_currentLexem.type() == comma)
            nextToken();
        else break;
    } while (true);

    if (_currentLexem.type() != semicolon)
        syntaxError("Expected ';'");
    nextToken();
}

// ------------------------------------------------------------
// Определение функции
// ------------------------------------------------------------
void Translator::parseFunctionDef(Token typeToken, const std::string& funcName) {
    SymbolTable::RecordType retType;
    if (typeToken.type() == kwint) retType = SymbolTable::RecordType::integer;
    else if (typeToken.type() == kwchar) retType = SymbolTable::RecordType::chr;
    else syntaxError("Expected type");

    // Текущий токен должен быть lpar (мы его уже прочитали в parseProgram)
    if (_currentLexem.type() != lpar) syntaxError("Expected '('");
    nextToken();

    // Параметры
    std::vector<std::pair<std::string, SymbolTable::RecordType>> params;
    if (_currentLexem.type() != rpar) {
        do {
            SymbolTable::RecordType pType;
            if (_currentLexem.type() == kwint) pType = SymbolTable::RecordType::integer;
            else if (_currentLexem.type() == kwchar) pType = SymbolTable::RecordType::chr;
            else syntaxError("Expected parameter type");
            nextToken();
            if (_currentLexem.type() != id) syntaxError("Expected parameter name");
            std::string pName = _currentLexem.getString();
            nextToken();
            params.push_back({ pName, pType });
        } while (_currentLexem.type() == comma && (nextToken(), true));
    }

    if (_currentLexem.type() != rpar) syntaxError("Expected ')'");
    nextToken();

    // Регистрируем функцию
    auto funcOp = _symTable.addFunc(funcName, retType, (int)params.size());
    if (!funcOp)
        syntaxError("Function '" + funcName + "' already declared");

    // Новая область
    Scope funcScope = enterScope();
    _currentScope = funcScope;
    _insideFunction = true;
    _funcScopes[funcName] = funcScope;   // запоминаем область для функции

    // Добавляем параметры как локальные переменные с учётом параметров
    for (const auto& p : params) {
        auto pOp = _symTable.addParam(p.first, funcScope, p.second);
        if (!pOp)
            syntaxError("Parameter '" + p.first + "' already declared");
    }

    if (_currentLexem.type() != lbrace) syntaxError("Expected '{'");
    nextToken();

    parseStmtList();

    if (_currentLexem.type() != rbrace) syntaxError("Expected '}'");
    nextToken();

    // Добавляем автоматический RET, если его нет
    bool hasRet = false;
    auto it = _atoms.find(funcScope);
    if (it != _atoms.end() && !it->second.empty()) {
        if (dynamic_cast<RetAtom*>(it->second.back().get()))
            hasRet = true;
    }
    if (!hasRet) {
        auto zero = std::make_shared<NumberOperand>(0);
        int m = _symTable.getM(funcScope);
        generateAtom(std::unique_ptr<RetAtom>(new RetAtom(zero, funcScope, m)), funcScope);
    }

    _insideFunction = false;
    exitScope(funcScope);
    _currentScope = GlobalScope;
}

// ------------------------------------------------------------
// Список операторов
// ------------------------------------------------------------
void Translator::parseStmtList() {
    while (_currentLexem.type() != rbrace && _currentLexem.type() != eof) {
        std::cout << "parseStmtList: token = ";
        _currentLexem.print(std::cout);
        std::cout << "\n";
        parseStatement();
        std::cout << "parseStmtList: back from parseStatement\n";
    }
}

void Translator::parseInStmt() {
    if (_currentLexem.type() != kwin) syntaxError("Expected 'in'");
    nextToken();
    if (_currentLexem.type() != id) syntaxError("Expected variable name");
    std::string varName = _currentLexem.getString();
    auto varOp = _symTable.checkVar(_currentScope, varName);
    if (!varOp) syntaxError("Variable '" + varName + "' not declared");
    nextToken();
    if (_currentLexem.type() != semicolon) syntaxError("Expected ';'");
    nextToken();
    // Генерируем атом IN: (IN, , , varOp)
    generateAtom(std::unique_ptr<UnaryOpAtom>(new UnaryOpAtom("IN", std::shared_ptr<Operand>(), varOp)), _currentScope);
}

// ------------------------------------------------------------
// Оператор
// ------------------------------------------------------------
void Translator::parseStatement() {
    std::cout << "parseStatement: token = ";
    _currentLexem.print(std::cout);
    std::cout << "\n";
    if (_currentLexem.type() == kwint || _currentLexem.type() == kwchar) {
        parseDeclareStmt();
    }
    else if (_currentLexem.type() == id) {
        std::string name = _currentLexem.getString();
        nextToken(); // переходим к следующему токену
        if (_currentLexem.type() == lpar) {
            // Это вызов функции
            parseCallStmt(name);
        }
        else if (_currentLexem.type() == opassign) {
            // Это присваивание
            parseAssignment(name);
        }
        else {
            syntaxError("Expected '=' or '(' after identifier");
        }
    }
    else if (_currentLexem.type() == kwif) {
        parseIfStmt();
    }
    else if (_currentLexem.type() == kwwhile) {
        parseWhileStmt();
    }
    else if (_currentLexem.type() == kwreturn) {
        parseReturnStmt();
    }
    else if (_currentLexem.type() == kwout) {
        parseOutStmt();
    }
    else if (_currentLexem.type() == kwin) {
        parseInStmt();
    }
    else if (_currentLexem.type() == lbrace) {
        parseBlock();
    }
    else {
        syntaxError("Unexpected token in statement");
    }
}

// ------------------------------------------------------------
// Присваивание
// ------------------------------------------------------------
void Translator::parseAssignment(const std::string& varName) {
    // Текущий токен должен быть opassign
    if (_currentLexem.type() != opassign) syntaxError("Expected '='");
    nextToken(); // пропускаем '='

    auto varOp = _symTable.checkVar(_currentScope, varName);
    if (!varOp) syntaxError("Variable '" + varName + "' not declared");

    auto expr = E();
    if (!expr) syntaxError("Invalid expression");
    std::cout << "parseAssignment: after E(), token = ";
    _currentLexem.print(std::cout);
    std::cout << "\n";

    generateAtom(std::unique_ptr<UnaryOpAtom>(new UnaryOpAtom("MOV", expr, varOp)), _currentScope);

    if (_currentLexem.type() != semicolon) syntaxError("Expected ';'");
    nextToken();
}

// ------------------------------------------------------------
// Вызов функции как оператор
// ------------------------------------------------------------
void Translator::parseCallStmt(const std::string& funcName) {
    // Текущий токен должен быть lpar
    if (_currentLexem.type() != lpar) syntaxError("Expected '('");
    nextToken();

    std::vector<std::shared_ptr<RValue>> args;
    if (_currentLexem.type() != rpar) {
        do {
            auto arg = E();
            if (!arg) syntaxError("Invalid argument expression");
            args.push_back(arg);
        } while (_currentLexem.type() == comma && (nextToken(), true));
    }

    if (_currentLexem.type() != rpar) syntaxError("Expected ')'");
    nextToken();

    auto funcOp = _symTable.checkFunc(funcName, (int)args.size());
    if (!funcOp) syntaxError("Function '" + funcName + "' not found or wrong number of arguments");

    for (auto& arg : args)
        generateAtom(std::unique_ptr<ParamAtom>(new ParamAtom(arg)), _currentScope);

    auto resultTemp = allocTemp(_currentScope);
    generateAtom(std::unique_ptr<CallAtom>(new CallAtom(funcOp, resultTemp)), _currentScope);

    if (_currentLexem.type() != semicolon) syntaxError("Expected ';'");
    nextToken();
}

// ------------------------------------------------------------
// if-else
// ------------------------------------------------------------
void Translator::parseIfStmt() {
    if (_currentLexem.type() != kwif) syntaxError("Expected 'if'");
    nextToken();
    if (_currentLexem.type() != lpar) syntaxError("Expected '('");
    nextToken();

    auto cond = E();
    if (!cond) syntaxError("Invalid condition");
    if (_currentLexem.type() != rpar) syntaxError("Expected ')'");
    nextToken();

    auto elseLabel = newLabel();
    auto endLabel = newLabel();

    auto zero = std::make_shared<NumberOperand>(0);
    generateAtom(std::unique_ptr<ConditionalJumpAtom>(
        new SimpleJumpAtom("EQ", cond, zero, elseLabel)), _currentScope);

    parseStatement();

    generateAtom(std::unique_ptr<JumpAtom>(new JumpAtom(endLabel)), _currentScope);

    generateAtom(std::unique_ptr<LabelAtom>(new LabelAtom(elseLabel)), _currentScope);

    if (_currentLexem.type() == kwelse) {
        nextToken();
        parseStatement();
    }

    generateAtom(std::unique_ptr<LabelAtom>(new LabelAtom(endLabel)), _currentScope);
}

// ------------------------------------------------------------
// while
// ------------------------------------------------------------
void Translator::parseWhileStmt() {
    if (_currentLexem.type() != kwwhile) syntaxError("Expected 'while'");
    nextToken();
    if (_currentLexem.type() != lpar) syntaxError("Expected '('");
    nextToken();

    auto startLabel = newLabel();
    auto endLabel = newLabel();

    generateAtom(std::unique_ptr<LabelAtom>(new LabelAtom(startLabel)), _currentScope);

    auto cond = E();
    if (!cond) syntaxError("Invalid condition");
    if (_currentLexem.type() != rpar) syntaxError("Expected ')'");
    nextToken();

    auto zero = std::make_shared<NumberOperand>(0);
    generateAtom(std::unique_ptr<ConditionalJumpAtom>(
        new SimpleJumpAtom("EQ", cond, zero, endLabel)), _currentScope);

    parseStatement();

    generateAtom(std::unique_ptr<JumpAtom>(new JumpAtom(startLabel)), _currentScope);

    generateAtom(std::unique_ptr<LabelAtom>(new LabelAtom(endLabel)), _currentScope);
}

// ------------------------------------------------------------
// return
// ------------------------------------------------------------
void Translator::parseReturnStmt() {
    if (_currentLexem.type() != kwreturn) syntaxError("Expected 'return'");
    nextToken();
    auto expr = E();
    if (!expr) syntaxError("Invalid return expression");
    std::cout << "parseReturnStmt: after E(), token = ";
    _currentLexem.print(std::cout);
    std::cout << "\n";

    int m = _symTable.getM(_currentScope);
    generateAtom(std::unique_ptr<RetAtom>(new RetAtom(expr, _currentScope, m)), _currentScope);

    if (_currentLexem.type() != semicolon) syntaxError("Expected ';'");
    nextToken();
}

// ------------------------------------------------------------
// out (вывод строки)
// ------------------------------------------------------------
void Translator::parseOutStmt() {
    try {
        if (_currentLexem.type() != kwout) syntaxError("Expected 'out'");
        nextToken();

        if (_currentLexem.type() != str) syntaxError("Expected string constant");
        std::string strVal = _currentLexem.getString();
        auto strOp = _strTable.add(strVal);
        std::cout << "parseOutStmt: read string: " << strVal << "\n";

        nextToken(); // переходим на токен после строки
        std::cout << "parseOutStmt: after nextToken(), token = ";
        _currentLexem.print(std::cout);
        std::cout << "\n";

        if (_currentLexem.type() != semicolon) {
            std::cout << "parseOutStmt: expected ';', got ";
            _currentLexem.print(std::cout);
            std::cout << "\n";
            syntaxError("Expected ';'");
        }
        nextToken(); // потребляем ';'
        std::cout << "parseOutStmt: after consuming ';', token = ";
        _currentLexem.print(std::cout);
        std::cout << "\n";

        std::cout << "parseOutStmt: before creating atom\n";
        auto atom = std::unique_ptr<UnaryOpAtom>(
            new UnaryOpAtom("OUT", std::shared_ptr<Operand>(strOp), std::shared_ptr<MemoryOperand>())
        );
        std::cout << "parseOutStmt: atom created\n";
        std::cout << "parseOutStmt: before generateAtom\n";
        generateAtom(std::move(atom), _currentScope);
        std::cout << "parseOutStmt: after generateAtom\n";

        std::cout << "parseOutStmt: OUT atom generated successfully\n";
    }
    catch (const std::exception& e) {
        std::cout << "parseOutStmt: caught exception: " << e.what() << "\n";
        throw;
    }
}

// ------------------------------------------------------------
// Блок (составной оператор)
// ------------------------------------------------------------
void Translator::parseBlock() {
    if (_currentLexem.type() != lbrace) syntaxError("Expected '{'");
    nextToken();
    parseStmtList();
    if (_currentLexem.type() != rbrace) syntaxError("Expected '}'");
    nextToken();
}

// ------------------------------------------------------------
// Выражения
// ------------------------------------------------------------
std::shared_ptr<RValue> Translator::E() {
    return E7();
}

std::shared_ptr<RValue> Translator::E7() {
    auto p = E6();
    if (!p) return nullptr;
    return E7_(p);
}

std::shared_ptr<RValue> Translator::E7_(std::shared_ptr<RValue> p) {
    if (_currentLexem.type() == op_or) {
        nextToken();
        auto q = E6();
        if (!q) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<BinaryOpAtom>(new SimpleBinaryOpAtom("OR", p, q, result)), _currentScope);
        return E7_(result);
    }
    return p;
}

std::shared_ptr<RValue> Translator::E6() {
    auto p = E5();
    if (!p) return nullptr;
    return E6_(p);
}

std::shared_ptr<RValue> Translator::E6_(std::shared_ptr<RValue> p) {
    if (_currentLexem.type() == op_and) {
        nextToken();
        auto q = E5();
        if (!q) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<BinaryOpAtom>(new SimpleBinaryOpAtom("AND", p, q, result)), _currentScope);
        return E6_(result);
    }
    return p;
}

std::shared_ptr<RValue> Translator::E5() {
    auto p = E4();
    if (!p) return nullptr;
    return E5_(p);
}

std::shared_ptr<RValue> Translator::E5_(std::shared_ptr<RValue> p) {
    LexemType type = _currentLexem.type();
    if (type == op_eq || type == op_ne || type == op_gt ||
        type == op_lt || type == op_ge || type == op_le) {
        std::string opName;
        switch (type) {
            case op_eq: opName = "EQ"; break;
            case op_ne: opName = "NE"; break;
            case op_gt: opName = "GT"; break;
            case op_lt: opName = "LT"; break;
            case op_ge: opName = "GE"; break;
            case op_le: opName = "LE"; break;
            default: break;
        }
        nextToken();
        auto q = E4();
        if (!q) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<CompareAtom>(
            new CompareAtom(opName, p, q, result)), _currentScope);
        return E5_(result);
    }
    return p;
}

std::shared_ptr<RValue> Translator::E4() {
    auto p = E3();
    if (!p) return nullptr;
    return E4_(p);
}

std::shared_ptr<RValue> Translator::E4_(std::shared_ptr<RValue> p) {
    LexemType type = _currentLexem.type();
    if (type == opplus || type == opminus) {
        std::string opName = (type == opplus) ? "ADD" : "SUB";
        nextToken();
        auto q = E3();
        if (!q) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<BinaryOpAtom>(new SimpleBinaryOpAtom(opName, p, q, result)), _currentScope);
        return E4_(result);
    }
    return p;
}

std::shared_ptr<RValue> Translator::E3() {
    auto p = E2();
    if (!p) return nullptr;
    return E3_(p);
}

std::shared_ptr<RValue> Translator::E3_(std::shared_ptr<RValue> p) {
    if (_currentLexem.type() == opmult) {
        nextToken();
        auto q = E2();
        if (!q) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<BinaryOpAtom>(new FnBinaryOpAtom("MUL", p, q, result)), _currentScope);
        return E3_(result);
    }
    return p;
}

std::shared_ptr<RValue> Translator::E2() {
    LexemType type = _currentLexem.type();
    if (type == opminus) {
        nextToken();
        auto p = E2();
        if (!p) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<UnaryOpAtom>(new UnaryOpAtom("NEG", p, result)), _currentScope);
        return result;
    } else if (type == opnot) {
        nextToken();
        auto p = E2();
        if (!p) return nullptr;
        auto result = allocTemp(_currentScope);
        generateAtom(std::unique_ptr<UnaryOpAtom>(new UnaryOpAtom("NOT", p, result)), _currentScope);
        return result;
    } else if (type == opplus) {
        nextToken();
        return E2();
    } else {
        return E1();
    }
}

std::shared_ptr<RValue> Translator::E1() {
    LexemType type = _currentLexem.type();
    if (type == id) {
        std::string name = _currentLexem.getString();
        Token idToken = _currentLexem;
        nextToken(); // переходим на следующий токен
        if (_currentLexem.type() == lpar) {
            // Вызов функции
            std::vector<std::shared_ptr<RValue>> args;
            nextToken(); // пропускаем '('
            if (_currentLexem.type() != rpar) {
                do {
                    auto arg = E();
                    if (!arg) syntaxError("Invalid argument expression");
                    args.push_back(arg);
                } while (_currentLexem.type() == comma && (nextToken(), true));
            }
            if (_currentLexem.type() != rpar) syntaxError("Expected ')'");
            nextToken(); // пропускаем ')'

            auto funcOp = _symTable.checkFunc(name, (int)args.size());
            if (!funcOp) syntaxError("Function '" + name + "' not found or wrong number of arguments");
            for (auto& arg : args)
                generateAtom(std::unique_ptr<ParamAtom>(new ParamAtom(arg)), _currentScope);
            auto resultTemp = allocTemp(_currentScope);
            generateAtom(std::unique_ptr<CallAtom>(new CallAtom(funcOp, resultTemp)), _currentScope);
            return resultTemp;
        }
        else {
            // Обычная переменная – оставляем _currentLexem как есть (уже следующий токен)
            auto op = _symTable.checkVar(_currentScope, name);
            if (!op) syntaxError("Variable '" + name + "' not declared");
            return op;
        }
    }
    else if (type == num) {
        int val = _currentLexem.getInt();
        nextToken();
        return std::make_shared<NumberOperand>(val);
    }
    else if (type == lpar) {
        nextToken();
        auto expr = E();
        if (!expr) return nullptr;
        if (_currentLexem.type() != rpar) syntaxError("Expected ')'");
        nextToken();
        return expr;
    }
    else {
        syntaxError("Unexpected token in primary expression");
        return nullptr;
    }
}

// ------------------------------------------------------------
// Вспомогательные методы для меток
// ------------------------------------------------------------
std::shared_ptr<LabelOperand> Translator::newLabel() {
    ++_labelCounter;
    return std::make_shared<LabelOperand>(_labelCounter);
}

// ------------------------------------------------------------
// Вывод результатов
// ------------------------------------------------------------
void Translator::printAtoms(std::ostream& out) {
    std::cout << "printAtoms: _atoms size = " << _atoms.size() << "\n";
    for (const auto& scopePair : _atoms) {
        Scope sc = scopePair.first;
        std::cout << "  Scope " << sc << " has " << scopePair.second.size() << " atoms\n";
        for (const auto& atom : scopePair.second) {
            out << (sc == GlobalScope ? 0 : sc) << " " << atom->toString() << "\n";
        }
    }
    out << std::flush;
}

void Translator::printTables(std::ostream& out) {
    out << "\n" << _symTable;
    out << "\n" << _strTable;
}

// ------------------------------------------------------------
// Генерация кода для 8080
// ------------------------------------------------------------
void Translator::saveRegs(std::ostream& stream) {
    stream << "    PUSH B\n";
    stream << "    PUSH D\n";
    stream << "    PUSH H\n";
    stream << "    PUSH PSW\n";
}

void Translator::loadRegs(std::ostream& stream) {
    stream << "    POP PSW\n";
    stream << "    POP H\n";
    stream << "    POP D\n";
    stream << "    POP B\n";
}

void Translator::generateProlog(std::ostream& stream) {
    stream << "ORG 0\n";
    stream << "LXI H, 0\n";
    stream << "SPHL\n";
    stream << "CALL main\n";
    stream << "END\n";
    stream << "@MULT:\n";
    stream << "; Code for MULT library function\n";
    stream << "@PRINT:\n";
    stream << "; Code for PRINT library function\n";
}

void Translator::generateFunction(std::ostream& stream, const std::string& function) {
    auto scopeIt = _funcScopes.find(function);
    if (scopeIt == _funcScopes.end()) return;
    Scope funcScope = scopeIt->second;
    int m = _symTable.getM(funcScope);

    stream << function << ":\n";
    for (int i = 0; i < m; ++i) {
        stream << "    LXI B, 0\n";
        stream << "    PUSH B\n";
    }

    auto it = _atoms.find(funcScope);
    if (it != _atoms.end()) {
        for (const auto& atom : it->second) {
            atom->generate(stream);
        }
    }
}

void Translator::generateCode(std::ostream& stream) {
    _symTable.calculateOffset();

    stream << "ORG 8000H\n";
    _symTable.generateGlobals(stream);
    _strTable.generateStrings(stream);
    generateProlog(stream);

    auto funcs = _symTable.functionNames();
    for (const auto& f : funcs) {
        generateFunction(stream, f);
    }
}